/**
 * @file
 * @brief  Thread CONTROL
 *
 * boucle à 200 Hz cadencée par un timer qui simule l'interruption de l'IMU ;
 * met à jour l'état des roues et mesure la période réelle.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "control.h"
#include "drivers/watchdog/watchdog.h"
#include "encoder.h"
#include "priorities.h"
#include "imu.h"
#include <zephyr/kernel.h>
#include <stdint.h>
#include "motor.h"
#include "balance.h"
#include "channels.h"
#include "safety_check.h"
#include "robot_config.h"
#include "robot_mode.h"
#include <zephyr/logging/log.h>
#include "recorder.h"
#include "wheels.h"
#include "boot.h"

LOG_MODULE_REGISTER(control, LOG_LEVEL_INF);

K_SEM_DEFINE(imu_ready, 0, 1);

static void imu_isr(struct k_timer *timer) {

    k_sem_give(&imu_ready);
}

/** Tout ce que la boucle garde d'un tour à l'autre. Utilisé par le thread control uniquement. */
static struct {
    struct wheel_state ws;
    struct imu_data imu;
    struct battery_state battery;
    balance_t balance;
    robot_mode_t mode;
    float cmd;
    bool fault;
    bool imu_started; /**< faux tant que l'angle de départ n'est pas connu */
    uint32_t hold_ms;
    uint32_t start_ms;
    uint32_t imu_bad_count;
} ctl;

/** Écrit dans les logs quand le robot change d'état. */
static void log_mode_change(robot_mode_t previous, robot_mode_t mode) {

    if (mode == previous) {
        return;
    }

    if (mode == ROBOT_FALLEN || mode == ROBOT_LOW_BATTERY) {

        LOG_WRN("Le robot est passe de l'etat %d a l'etat %d", previous, mode);

    } else if (mode == ROBOT_FAULT) {

        LOG_ERR("Le robot est passe de l'etat %d a l'etat %d", previous, mode);

    } else {

        LOG_INF("Le robot est passe de l'etat %d a l'etat %d", previous, mode);
    }
}

/** Affiche chaque seconde la période la plus courte et la plus longue de la boucle. */
static void log_period(uint32_t dt_us) {

    static uint32_t min_us = UINT32_MAX;
    static uint32_t max_us;
    static uint32_t ticks;

    if (dt_us < min_us) {
        min_us = dt_us;
    }
    if (dt_us > max_us) {
        max_us = dt_us;
    }

    if (++ticks % (1000 / CONTROL_PERIOD_MS) == 0) {

        LOG_DBG("periode : min %u us, max %u us", min_us, max_us);
        min_us = UINT32_MAX;
        max_us = 0;
    }
}

/** Publie l'état du robot pour les autres threads. */
static void publish_state(float angle, float speed, float cmd, robot_mode_t mode) {

    struct robot_state state = {
        .angle = angle,
        .speed = speed,
        .cmd = cmd,
        .mode = mode,
    };

    zbus_chan_pub(&robot_state_chan, &state, K_NO_WAIT);
}

K_TIMER_DEFINE(control_timer, imu_isr, NULL);

/** Lit les encodeurs. Renvoie faux si la lecture échoue. */
static bool read_wheels(float dt) {

    float left_deg = 0.0f;
    float right_deg = 0.0f;
    int err = encoder_read(&left_deg, &right_deg);

    if (err != 0) {
        if (ctl.mode != ROBOT_FAULT) {
            LOG_ERR("encodeurs : lecture echouee (%d)", err);
        }
        return false;
    }

    wheel_update(&ctl.ws, left_deg, right_deg, dt);
    return true;
}

/** Lit la dernière mesure de batterie. Renvoie faux si elle est périmée. */
static bool read_battery(void) {

    zbus_chan_read(&battery_chan, &ctl.battery, K_NO_WAIT);

    if (safety_battery_stale(k_uptime_get_32(), ctl.battery.time_ms)) {
        if (ctl.mode != ROBOT_FAULT) {
            LOG_ERR("batterie : plus de mesure recente");
        }
        return false;
    }
    return true;
}

/** Lit l'IMU. Renvoie faux si elle est absente ou débranchée. */
static bool read_imu(void) {

    int err = imu_read(&ctl.imu);

    if (err == 0 && safety_imu_lost(&ctl.imu_bad_count, ctl.imu.accel)) {
        err = -EIO;
    }

    if (err != 0) {
        if (ctl.mode != ROBOT_FAULT) {
            LOG_ERR("IMU : lecture echouee (%d)", err);
        }
        return false;
    }
    return true;
}

/** Calcule la commande des moteurs, et regarde si le robot est tombé ou peut démarrer. */
static void update_balance(float dt, struct robot_events *ev) {

    float accel_forward = IMU_SIGN_FORWARD * ctl.imu.accel[IMU_AXIS_FORWARD];
    float accel_vertical = IMU_SIGN_VERTICAL * ctl.imu.accel[IMU_AXIS_VERTICAL];
    float gyro_pitch = IMU_SIGN_PITCH * ctl.imu.gyro[IMU_AXIS_PITCH];

    if (!ctl.imu_started) {
        float start_angle = angle_from_accel(accel_forward, accel_vertical);
        balance_init(&ctl.balance, start_angle);
        ctl.imu_started = true;
    }

    ctl.cmd = balance_update(&ctl.balance, 0, ctl.ws.speed_wheel, accel_forward, accel_vertical, gyro_pitch, dt);

    if (safety_is_fallen(ctl.balance.filter.angle)) {
        ev->fallen = true;
    }
    ev->can_start = safety_can_start(&ctl.hold_ms, ctl.balance.filter.angle, gyro_pitch) && !recorder_is_busy();
}

/** Prépare le passage en équilibre : le calcul repart de l'angle actuel. */
static void start_balance(void) {

    balance_init(&ctl.balance, ctl.balance.filter.angle);
    ctl.cmd = 0.0f;
    ctl.start_ms = k_uptime_get_32();
}

/** Envoie la commande aux moteurs en équilibre, les coupe dans tous les autres cas. */
static void drive_motors(void) {

    if (ctl.mode != ROBOT_BALANCE) {
        ctl.cmd = 0.0f;
        motor_stop();
        return;
    }

    if (MOTORS_ENABLED) {

        int err = motor_set(ctl.cmd, ctl.cmd);

        if (err != 0) {
            ctl.fault = true;
            LOG_ERR("motor_set a echoue (%d)", err);
        }
    }
}

/** Enregistre l'essai en cours, et demande sa copie en flash quand il se termine. */
static void record_trial(robot_mode_t previous) {

    if (ctl.mode != ROBOT_BALANCE && previous != ROBOT_BALANCE) {
        return;
    }

    struct datalog_entry entry = {
        .time_ms = k_uptime_get_32(),
        .angle = ctl.balance.filter.angle,
        .target_angle = ctl.balance.pid.target_angle,
        .speed = ctl.ws.speed_wheel,
        .cmd = ctl.cmd,
    };
    recorder_add(&entry);

    if (ctl.mode != ROBOT_BALANCE && k_uptime_get_32() - ctl.start_ms >= DATALOG_MIN_MS) {
        recorder_save(ctl.mode);
    }
}

static void thread_control(void *p1, void *p2, void *p3) {

    ctl.fault = !boot_wait();

    uint32_t last = k_cycle_get_32();

    balance_init(&ctl.balance, 0.0f);

    k_timer_start(&control_timer, K_MSEC(CONTROL_PERIOD_MS), K_MSEC(CONTROL_PERIOD_MS));

    int err = motor_take();
    if (err != 0) {
        ctl.fault = true;
        LOG_ERR("motor_take() a echoue (%d)", err);
    }

    err = watchdog_init();
    if (err != 0) {
        ctl.fault = true;
        LOG_ERR("watchdog_init a echoue (%d)", err);
    }

    while (1) {

        k_sem_take(&imu_ready, K_FOREVER);

        uint32_t now = k_cycle_get_32();
        uint32_t dt_us = k_cyc_to_us_floor32(now - last);
        last = now;

        float dt = dt_us / 1e6f;

        bool wheels_ok = read_wheels(dt);
        bool battery_ok = read_battery();
        bool imu_ok = read_imu();

        struct robot_events ev = {
            .fault = ctl.fault || !wheels_ok || !battery_ok || !imu_ok,
            .battery_low = ctl.battery.low,
        };

        if (imu_ok) {
            update_balance(dt, &ev);
        }

        robot_mode_t previous = ctl.mode;
        ctl.mode = robot_mode_next(ctl.mode, &ev);

        log_mode_change(previous, ctl.mode);

        if (ctl.mode == ROBOT_BALANCE && previous != ROBOT_BALANCE) {
            start_balance();
        }

        drive_motors();
        record_trial(previous);
        publish_state(ctl.balance.filter.angle, ctl.ws.speed_wheel, ctl.cmd, ctl.mode);

        log_period(dt_us);

        watchdog_feed();
    }
}

K_THREAD_DEFINE(thread_control_id, STACK_SIZE, thread_control, NULL, NULL, NULL, PRIORITY_CONTROL, 0, 0);

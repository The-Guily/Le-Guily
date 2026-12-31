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

static void thread_control(void *p1, void *p2, void *p3) {

    bool fault = !boot_wait();

    uint32_t last = k_cycle_get_32();

    struct wheel_state ws = {0};
    struct imu_data imu = {0};
    balance_t balance;
    float cmd = 0.0f;

    robot_mode_t mode = ROBOT_IDLE;

    uint32_t hold_ms = 0;

    struct battery_state battery = {0};

    bool first_imu = true;

    uint32_t start_ms = 0;
    uint32_t imu_bad_count = 0;

    balance_init(&balance, 0.0f);

    k_timer_start(&control_timer, K_MSEC(CONTROL_PERIOD_MS), K_MSEC(CONTROL_PERIOD_MS));

    int err = motor_take();
    if (err != 0) {
        fault = true;
        LOG_ERR("motor_take() a echoue (%d)", err);
    }

    err = watchdog_init();
    if (err != 0) {
        fault = true;
        LOG_ERR("watchdog_init a echoue (%d)", err);
    }

    while (1) {

        k_sem_take(&imu_ready, K_FOREVER);

        uint32_t now = k_cycle_get_32();
        uint32_t dt_us = k_cyc_to_us_floor32(now - last);
        last = now;

        float dt = dt_us / 1e6f;

        float left_deg = 0.0f;
        float right_deg = 0.0f;
        int wheel_err = encoder_read(&left_deg, &right_deg);

        if (wheel_err == 0) {

            wheel_update(&ws, left_deg, right_deg, dt);

        } else if (mode != ROBOT_FAULT) {

            LOG_ERR("encodeurs : lecture echouee (%d)", wheel_err);
        }

        zbus_chan_read(&battery_chan, &battery, K_NO_WAIT);

        bool battery_stale = safety_battery_stale(k_uptime_get_32(), battery.time_ms);

        if (battery_stale && mode != ROBOT_FAULT) {
            LOG_ERR("batterie : plus de mesure recente");
        }

        struct robot_events ev = {

            .fault = fault || (wheel_err != 0) || battery_stale,
            .battery_low = battery.low,
        };

        int imu_err = imu_read(&imu);

        if (imu_err == 0 && safety_imu_lost(&imu_bad_count, imu.accel)) {
            imu_err = -EIO;
        }

        if (imu_err == 0) {

            float accel_forward = IMU_SIGN_FORWARD * imu.accel[IMU_AXIS_FORWARD];
            float accel_vertical = IMU_SIGN_VERTICAL * imu.accel[IMU_AXIS_VERTICAL];
            float gyro_pitch = IMU_SIGN_PITCH * imu.gyro[IMU_AXIS_PITCH];

            if (first_imu) {
                float start_angle = angle_from_accel(accel_forward, accel_vertical);
                balance_init(&balance, start_angle);
                first_imu = false;
            }

            cmd = balance_update(&balance, 0, ws.speed_wheel, accel_forward, accel_vertical, gyro_pitch, dt);

            if (safety_is_fallen(balance.filter.angle)) {
                ev.fallen = true;
            }
            ev.can_start = safety_can_start(&hold_ms, balance.filter.angle, gyro_pitch) && !recorder_is_busy();
        } else {

            ev.fault = true;

            if (mode != ROBOT_FAULT) {
                LOG_ERR("IMU : lecture echouee (%d)", imu_err);
            }
        }

        robot_mode_t previous = mode;
        mode = robot_mode_next(mode, &ev);

        log_mode_change(previous, mode);

        if (mode == ROBOT_BALANCE && previous != ROBOT_BALANCE) {
            balance_init(&balance, balance.filter.angle);
            cmd = 0.0f;
            start_ms = k_uptime_get_32();
        }

        if (mode != ROBOT_BALANCE) {
            cmd = 0.0f;
            motor_stop();
        } else if (MOTORS_ENABLED) {

            err = motor_set(cmd, cmd);

            if (err != 0) {

                fault = true;
                LOG_ERR("motor_set a echoue (%d)", err);
            }
        }

        if (mode == ROBOT_BALANCE || previous == ROBOT_BALANCE) {

            struct datalog_entry entry = {
                .time_ms = k_uptime_get_32(),
                .angle = balance.filter.angle,
                .target_angle = balance.pid.target_angle,
                .speed = ws.speed_wheel,
                .cmd = cmd,
            };
            recorder_add(&entry);
        }
        if (previous == ROBOT_BALANCE && mode != ROBOT_BALANCE && k_uptime_get_32() - start_ms >= DATALOG_MIN_MS) {
            recorder_save(mode);
        }

        publish_state(balance.filter.angle, ws.speed_wheel, cmd, mode);

        log_period(dt_us);

        watchdog_feed();
    }
}

K_THREAD_DEFINE(thread_control_id, STACK_SIZE, thread_control, NULL, NULL, NULL, PRIORITY_CONTROL, 0, 0);

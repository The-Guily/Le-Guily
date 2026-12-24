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
#include <zephyr/sys/printk.h>
#include <stdint.h>
#include "motor.h"
#include "balance.h"
#include "channels.h"
#include "safety_check.h"

#define MOTORS_ENABLED 0

K_SEM_DEFINE(imu_ready, 0, 1);

static void imu_isr(struct k_timer *timer) {

    k_sem_give(&imu_ready);
}

K_TIMER_DEFINE(control_timer, imu_isr, NULL); // Simulation interuption IMU

static void thread_control(void *p1, void *p2, void *p3) {

    uint32_t last = k_cycle_get_32();
    uint32_t min_us = UINT32_MAX, max_us = 0, ticks = 0;

    struct wheel_state ws = {0};
    struct imu_data imu = {0};
    balance_t balance;
    float cmd = 0.0f;

    bool stopped = false;

    bool first_imu = true;

    balance_init(&balance, 0.0f);

    k_timer_start(&control_timer, K_MSEC(5), K_MSEC(5));

    if (motor_take() != 0) {
        stopped = true;
    }

    if (watchdog_init() != 0) {
        stopped = true;
    }

    while (1) {

        k_sem_take(&imu_ready, K_FOREVER);

        uint32_t now = k_cycle_get_32();
        uint32_t dt_us = k_cyc_to_us_floor32(now - last);
        last = now;

        float dt = dt_us / 1e6f;

        wheel_update(&ws, dt);

        if (imu_read(&imu) == 0) {

            if (first_imu) {
                float start_angle = angle_from_accel(imu.accel[0], imu.accel[2]);
                balance_init(&balance, start_angle);
                first_imu = false;
            }
            // axes à vérifier avec le capteur
            cmd = balance_update(&balance, 0, ws.speed_wheel, imu.accel[0], imu.accel[2], imu.gyro[1], dt);

            if (safety_is_fallen(balance.filter.angle)) {
                stopped = true;
            }
        } else {
            stopped = true;
        }

        if (stopped) {
            cmd = 0.0f;
            motor_stop();
        } else if (MOTORS_ENABLED) {

            if (motor_set(cmd, cmd) != 0) {

                stopped = true; // coupure au tour suivant, 5 ms plus tard
            }
        }

        struct robot_state state = {
            .angle = balance.filter.angle,
            .speed = ws.speed_wheel,
            .cmd = cmd,
            .stopped = stopped,
        };

        zbus_chan_pub(&robot_state_chan, &state, K_NO_WAIT);

        if (dt_us < min_us) {
            min_us = dt_us;
        }
        if (dt_us > max_us) {
            max_us = dt_us;
        }

        if (++ticks % 200 == 0) { // une fois par seconde

            printk("periode : min %u us, max %u us\n", min_us, max_us);
            min_us = UINT32_MAX;
            max_us = 0;
        }
        watchdog_feed();
    }
}

K_THREAD_DEFINE(thread_control_id, STACK_SIZE, thread_control, NULL, NULL, NULL, PRIORITY_CONTROL, 0, 0);

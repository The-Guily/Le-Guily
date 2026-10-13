/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : control.c
 *  Rôle    : Thread de controle de priorité 0
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */


#include "control.h"
#include "include.h"
#include "priorities.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

K_SEM_DEFINE(imu_ready, 0, 1);

static void imu_isr(struct k_timer *timer){

    k_sem_give(&imu_ready);

}

K_TIMER_DEFINE(control_timer, imu_isr, NULL); // Simulation interuption IMU

static void thread_control(void *p1, void *p2, void *p3)
{

    uint32_t last = k_cycle_get_32();
    uint32_t min_us = UINT32_MAX, max_us = 0, ticks = 0;

   struct wheel_state ws = {0};

    k_timer_start(&control_timer, K_MSEC(5), K_MSEC(5));

    while (1) {

        k_sem_take(&imu_ready, K_FOREVER);

        uint32_t now = k_cycle_get_32();
        uint32_t dt_us = k_cyc_to_us_floor32(now - last);
        last = now;

        wheel_update(&ws, dt_us / 1e6f);

        if (dt_us < min_us) min_us = dt_us;
        if (dt_us > max_us) max_us = dt_us;

        if (++ticks % 200 == 0) {          // une fois par seconde

            printk("periode : min %u us, max %u us\n", min_us, max_us);
            min_us = UINT32_MAX;
            max_us = 0;
        }
    }
}

K_THREAD_DEFINE(thread_control_id, STACK_SIZE, thread_control, NULL, NULL, NULL,
                PRIORITY_CONTROL, 0, 0);


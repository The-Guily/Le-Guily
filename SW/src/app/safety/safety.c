/**
 * @file
 * @brief  Thread SAFETY
 *
 * lit la tension de la batterie toutes les 500 ms et en calcule une moyenne glissante sur 10 mesures.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/kernel.h>
#include "priorities.h"
#include "battery.h"
#include "safety.h"
#include "channels.h"
#include "safety_check.h"
#include "robot_config.h"
#include <zephyr/logging/log.h>
#include "boot.h"

LOG_MODULE_REGISTER(safety, LOG_LEVEL_INF);

static float buffer[10];
static int index = 0;
static int count = 0;
static float sum = 0.0f;
static float moyenne;
static bool warned;
static bool read_failed;

static float moving_average(float new_value) {

    if (count == 10) {

        sum -= buffer[index];

    } else {

        count++;
    }
    buffer[index] = new_value;

    sum += new_value;

    index = (index + 1) % 10;

    moyenne = sum / count;

    return moyenne;
}

static void thread_safety(void *p1, void *p2, void *p3) {

    (void)boot_wait();

    static uint32_t compteur;

    static int32_t mvs = 1500;
    static uint32_t low_count;

    while (1) {

        if ((compteur % 10) == 0) {

            int err = battery_read_mv(&mvs);

            if (err == 0) {

                read_failed = false;

                moving_average(mvs);

                struct battery_state battery = {
                    .voltage_mv = (int32_t)moyenne,
                    .low = safety_battery_low(&low_count, (int32_t)moyenne),
                    .time_ms = k_uptime_get_32(),
                };

                if (battery.voltage_mv < VBAT_WARN_MV && !warned) {
                    warned = true;
                    LOG_WRN("batterie faible : %d mV, a recharger", battery.voltage_mv);
                }

                zbus_chan_pub(&battery_chan, &battery, K_MSEC(10));

                LOG_DBG("VBAT = %d mV", battery.voltage_mv);
                compteur = 0;

            } else if (!read_failed) {

                read_failed = true;
                LOG_ERR("mesure de la batterie impossible (%d)", err);
            }
        }

        compteur++;

        k_msleep(50);
    }
}

K_THREAD_DEFINE(thread_safety_id, STACK_SIZE, thread_safety, NULL, NULL, NULL, PRIORITY_SAFETY, 0, 0);

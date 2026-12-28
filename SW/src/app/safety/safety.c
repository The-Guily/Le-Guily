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
#include <zephyr/sys/printk.h>
#include "priorities.h"
#include "battery.h"
#include "safety.h"
#include "channels.h"
#include "safety_check.h"
#include "robot_config.h"

static float buffer[10];
static int index = 0;
static int count = 0;
static float sum = 0.0f;
static float moyenne;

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

    static uint32_t compteur;

    static int32_t mvs = 1500;
    static uint32_t low_count;

    while (1) {

        if ((compteur % 10) == 0) {

            if (battery_read_mv(&mvs) == 0) {

                moving_average(mvs);

                struct battery_state battery = {
                    .voltage_mv = (int32_t)moyenne,
                    .low = safety_battery_low(&low_count, (int32_t)moyenne),
                };

                if (battery.voltage_mv < VBAT_WARN_MV) {
                    printk("Batterie faible : a recharger\n");
                }
                zbus_chan_pub(&battery_chan, &battery, K_MSEC(10));

                printk("VBAT = %d mV\n", (int)moyenne);
                compteur = 0;
            }
        }

        compteur++;

        k_msleep(50);
    }
}

K_THREAD_DEFINE(thread_safety_id, STACK_SIZE, thread_safety, NULL, NULL, NULL, PRIORITY_SAFETY, 0, 0);

/**
 * @file
 * @brief  Thread TELEMETRY
 *
 * envoie la tension de la batterie (mV) en notification BLE toutes les 150 ms.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "telemetry.h"
#include <zephyr/kernel.h>
#include "priorities.h"
#include "ble.h"
#include "channels.h"
#include <errno.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(telemetry, LOG_LEVEL_INF);

static bool send_failed = false;

static void thread_telemetry(void *p1, void *p2, void *p3) {

    while (1) {

        struct battery_state battery;

        if (zbus_chan_read(&battery_chan, &battery, K_MSEC(10)) == 0 && battery.voltage_mv > 0) {

            int err = ble_send(&battery.voltage_mv, sizeof(battery.voltage_mv));

            if (err == 0) {

                send_failed = false;

            } else if (err != -ENOTCONN && err != -EAGAIN && !send_failed) {

                send_failed = true;
                LOG_WRN("envoi Bluetooth impossible (%d)", err);
            }
        }
        k_msleep(150);
    }
}

K_THREAD_DEFINE(thread_telemetry_id, STACK_SIZE, thread_telemetry, NULL, NULL, NULL, PRIORITY_TELEMETRY, 0, 0);

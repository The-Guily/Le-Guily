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
#include <zephyr/sys/printk.h>
#include "priorities.h"
#include "ble.h"
#include "battery.h"


static void thread_telemetry(void *p1, void *p2, void *p3)
{
    while (1) {

        int32_t mv;

        if (battery_read_mv(&mv) == 0) {
	        ble_send(&mv, sizeof(mv));
        }

        k_msleep(150);
    }
}

K_THREAD_DEFINE(thread_telemetry_id, STACK_SIZE, thread_telemetry, NULL, NULL, NULL,
                PRIORITY_TELEMETRY, 0, 0);
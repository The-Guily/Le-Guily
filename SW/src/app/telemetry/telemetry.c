/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : telemetry.c
 *  Rôle    : Controle du thread telemetry
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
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
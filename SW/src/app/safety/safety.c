/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : safety.c
 *  Rôle    : Thread de sécurité de priorité 1
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "priorities.h"
#include "include.h"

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

static void thread_safety(void *p1, void *p2, void *p3)
{

    static uint32_t compteur;

    static int32_t mvs = 1500;

    while (1) {


        if ((compteur % 10) == 0){

            if (battery_read_mv(&mvs) == 0) {

                moving_average(mvs);

                printk("VBAT = %d mV\n", (int)moyenne);
                compteur = 0;
            }
        }

        compteur++;

        k_msleep(50);
    }
}

K_THREAD_DEFINE(thread_safety_id, STACK_SIZE, thread_safety, NULL, NULL, NULL,
                PRIORITY_SAFETY, 0, 0);


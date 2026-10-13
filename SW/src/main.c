/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : main.c
 *  Rôle    : Point d'entrée du firmware (Zephyr RTOS - STM32WB55)
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include "include.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

int main(void)
{
    battery_init();
    encoder_init();
    ble_init();
    imu_init();
    printk("main terminé, les threads continuent\n");
    return 0;
}
/**
 * @file
 * @brief  Point d'entrée du firmware.
 *
 * Initialise les drivers (batterie, encodeurs, BLE, IMU). Les threads
 * démarrent ensuite tout seuls, sans être lancés depuis main().
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "include.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

int main(void) {

    battery_init(); // batt
    encoder_init();
    ble_init();
    imu_init();
    ext_uart_init();
    motor_init();
    printk("main terminé, les threads continuent\n");
    return 0;
}

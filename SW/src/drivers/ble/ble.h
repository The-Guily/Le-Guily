/**
 * @file
 * @brief  Driver Bluetooth Low Energy
 * 
 * annonce du robot et envoi de la télémétrie.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef BLE_H
#define BLE_H

#include <stdint.h>

int ble_init(void);
int ble_send(const void *data, uint16_t len);

#endif /* BLE_H */

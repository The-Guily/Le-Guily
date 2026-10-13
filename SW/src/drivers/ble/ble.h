/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : ble.h
 *  Rôle    : Bluetooth
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */


#include <stdint.h>

int ble_init(void);
int ble_send(const void *data, uint16_t len);
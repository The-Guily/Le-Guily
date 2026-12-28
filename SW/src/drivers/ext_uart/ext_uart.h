/**
 * @file
 * @brief  Driver liaison série avec la passerelle ESP32
 *
 * réception par interruption et envoi des trames sur LPUART1.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef EXT_UART_H
#define EXT_UART_H

#include <stddef.h>
#include <stdint.h>
#include <zephyr/kernel.h>

int ext_uart_init(void);
int ext_uart_read_byte(uint8_t *byte, k_timeout_t timeout);
void ext_uart_send(const uint8_t *data, size_t length);

#endif
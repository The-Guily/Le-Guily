#ifndef EXT_UART_H
#define EXT_UART_H

#include <stddef.h>
#include <stdint.h>
#include <zephyr/kernel.h>

int ext_uart_init(void);
int ext_uart_read_byte(uint8_t *byte, k_timeout_t timeout);
void ext_uart_send(const uint8_t *data, size_t length);

#endif /* EXT_UART_H */
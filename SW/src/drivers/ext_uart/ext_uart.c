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

#include "driver_init.h"
#include "ext_uart.h"
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <stdbool.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(ext_uart, LOG_LEVEL_INF);

static const struct device *const uart_dev = DEVICE_DT_GET(DT_NODELABEL(lpuart1));

K_MSGQ_DEFINE(rx_queue, sizeof(uint8_t), 128, 1);

static void uart_isr(const struct device *dev, void *user_data) {

    ARG_UNUSED(user_data);

    uint8_t byte;

    uart_irq_update(dev);

    if (!uart_irq_rx_ready(dev)) {

        return;
    }

    static bool overflow;

    while (uart_fifo_read(dev, &byte, 1) == 1) {

        if (k_msgq_put(&rx_queue, &byte, K_NO_WAIT) != 0 && !overflow) {
            overflow = true;
            LOG_WRN("file pleine : octets de l'ESP32 perdus");
        }
    }
}

int ext_uart_read_byte(uint8_t *byte, k_timeout_t timeout) {

    return k_msgq_get(&rx_queue, byte, timeout);
}

void ext_uart_send(const uint8_t *data, size_t length) {

    for (size_t i = 0; i < length; i++) {

        uart_poll_out(uart_dev, data[i]);
    }
}

int ext_uart_init(void) {
    if (!device_is_ready(uart_dev)) {

        return -ENODEV;
    }

    uart_irq_callback_user_data_set(uart_dev, uart_isr, NULL);

    uart_irq_rx_enable(uart_dev);

    return 0;
}

LEGUILY_DRIVER_DEFINE(ext_uart, ext_uart_init, NULL);

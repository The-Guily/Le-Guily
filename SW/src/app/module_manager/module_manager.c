/**
 * @file
 * @brief  Thread MODULE MANAGER
 *
 * boucle vide pour l'instant (réveil toutes les 100 ms) ;
 * accueillera le décodage des trames des extensions.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "module_manager.h"
#include <zephyr/kernel.h>
#include "priorities.h"
#include "ext_uart.h"
#include "leguily_frame.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(module_manager, LOG_LEVEL_INF);

static void thread_module_manager(void *p1, void *p2, void *p3) {

    uint8_t byte;
    leguily_frame_memory_t decoder;

    leguily_init_frame(&decoder);

    uint8_t frame[LEGUILY_LENGTH_FRAME];

    uint8_t length = leguily_build_frame(LEGUILY_BROADCAST_ID, LEGUILY_MSG_HEARTBEAT, NULL, 0, frame, sizeof(frame));

    if (length == 0) {

        LOG_ERR("heartbeat impossible a construire");
    }

    uint32_t last_heartbeat_ms = 0;

    while (1) {

        if (ext_uart_read_byte(&byte, K_MSEC(10)) == 0) {

            if (leguily_received_byte(&decoder, byte)) {

                LOG_DBG("trame : id 0x%02X, type 0x%02X, longueur %u", decoder.leguily_frame_received[LEGUILY_FRAME_POS_ID],
                        decoder.leguily_frame_received[LEGUILY_FRAME_POS_TYPE], decoder.leguily_frame_received[LEGUILY_FRAME_POS_LENGTH]);
            }
        }

        uint32_t now_ms = k_uptime_get_32();

        if ((now_ms - last_heartbeat_ms) >= LEGUILY_HEARTBEAT_PERIOD_MS) {

            ext_uart_send(frame, length);
            last_heartbeat_ms = now_ms;
        }
    }
}

K_THREAD_DEFINE(thread_module_manager_id, STACK_SIZE, thread_module_manager, NULL, NULL, NULL, PRIORITY_MODULE_MANAGER, 0, 0);

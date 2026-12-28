/**
 * @file
 * @brief  Construction et vérification des trames du protocole LeGuily-Module
 *
 * partagé entre la passerelle ESP32 (librairie Arduino) et la base STM32 (Zephyr).
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "leguily_protocol.h"
#include "leguily_frame.h"

#include <string.h>
#include <stdbool.h>

#define LEGUILY_BITS_PER_BYTE 8U

void leguily_init_frame(leguily_frame_memory_t *leguily_frame_init) {

    leguily_frame_init->leguily_frame_state = LEGUILY_WAITING_SOF;
    leguily_frame_init->leguily_payload_cpt = 0;
}

uint8_t leguily_crc8(const uint8_t *octet, uint16_t number) {

    uint8_t crc = 0x00;

    for (uint16_t i = 0; i < number; i++) {

        crc ^= octet[i];

        for (uint8_t j = 0; j < LEGUILY_BITS_PER_BYTE; j++) {

            uint8_t msb = crc & 0x80;
            crc = crc << 1;
            if (msb != 0) {

                crc ^= 0x07;
            }
        }
    }

    return crc;
}

bool leguily_received_byte(leguily_frame_memory_t *frame_memory, uint8_t byte_received) {

    switch (frame_memory->leguily_frame_state) {

        case LEGUILY_WAITING_SOF:

            if (byte_received == LEGUILY_START_OF_FRAME) {

                frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_SOF] = byte_received;
                frame_memory->leguily_frame_state = LEGUILY_WAITING_ID;
                frame_memory->leguily_payload_cpt = 0;
            }

            break;

        case LEGUILY_WAITING_ID:

            frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_ID] = byte_received;
            frame_memory->leguily_frame_state = LEGUILY_WAITING_TYPE;

            break;

        case LEGUILY_WAITING_TYPE:

            frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_TYPE] = byte_received;
            frame_memory->leguily_frame_state = LEGUILY_WAITING_LENGTH;

            break;

        case LEGUILY_WAITING_LENGTH:

            frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_LENGTH] = byte_received;

            if (frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_LENGTH] > LEGUILY_MAX_LENGTH_PAYLOAD) {

                frame_memory->leguily_frame_state = LEGUILY_WAITING_SOF;
                return false;
            }

            if (frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_LENGTH] == 0) {

                frame_memory->leguily_frame_state = LEGUILY_WAITING_CRC;

            } else {

                frame_memory->leguily_frame_state = LEGUILY_WAITING_PAYLOAD;
            }

            break;

        case LEGUILY_WAITING_PAYLOAD:

            frame_memory->leguily_frame_received[LEGUILY_HEADER_SIZE + frame_memory->leguily_payload_cpt] = byte_received;
            frame_memory->leguily_payload_cpt++;

            if (frame_memory->leguily_payload_cpt >= frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_LENGTH]) {

                frame_memory->leguily_frame_state = LEGUILY_WAITING_CRC;
                frame_memory->leguily_payload_cpt = 0;
            }

            break;

        case LEGUILY_WAITING_CRC:

            frame_memory->leguily_frame_state = LEGUILY_WAITING_SOF;

            if (leguily_crc8(&frame_memory->leguily_frame_received[1],
                             LEGUILY_HEADER_SIZE - 1 + frame_memory->leguily_frame_received[LEGUILY_FRAME_POS_LENGTH]) == byte_received) {

                return true;
            }

            break;

        default:

            return false;
            break;
    }
    return false;
}

uint8_t leguily_build_frame(uint8_t id_module, leguily_type_message_t type_message, const uint8_t *payload, uint8_t length_payload, uint8_t *frame,
                            uint8_t length_frame) {

    if ((frame == NULL) || (length_payload > LEGUILY_MAX_LENGTH_PAYLOAD)) {

        return 0;
    }

    if ((length_payload != 0) && (payload == NULL)) {

        return 0;
    }

    uint8_t frame_needed = LEGUILY_HEADER_SIZE + length_payload + LEGUILY_CRC_SIZE;

    if (length_frame < frame_needed) {

        return 0;
    }

    frame[LEGUILY_FRAME_POS_SOF] = LEGUILY_START_OF_FRAME;
    frame[LEGUILY_FRAME_POS_ID] = id_module;
    frame[LEGUILY_FRAME_POS_TYPE] = (uint8_t)type_message;
    frame[LEGUILY_FRAME_POS_LENGTH] = length_payload;

    if (length_payload != 0) {

        memcpy(&frame[LEGUILY_HEADER_SIZE], payload, length_payload);
    }
    frame[LEGUILY_HEADER_SIZE + length_payload] = leguily_crc8(&frame[LEGUILY_FRAME_POS_ID], LEGUILY_HEADER_SIZE - 1 + length_payload);

    return frame_needed;
}

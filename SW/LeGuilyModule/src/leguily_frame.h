/**
 * @file
 * @brief  Construction et vérification des trames du protocole LeGuily-Module
 *
 * Partagé entre la passerelle ESP32 (librairie Arduino) et la base STM32 (Zephyr).
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef LEGUILY_FRAME_H /* protection contre la double inclusion */
#define LEGUILY_FRAME_H

#include "leguily_protocol.h"
#include <stdint.h>

#ifdef __cplusplus /* vrai seulement quand un compilateur C++ lit ce fichier */
extern "C" {
#endif

typedef enum leguily_frame_state {

    LEGUILY_WAITING_SOF,
    LEGUILY_WAITING_ID,
    LEGUILY_WAITING_TYPE,
    LEGUILY_WAITING_LENGTH,
    LEGUILY_WAITING_PAYLOAD,
    LEGUILY_WAITING_CRC

} leguily_frame_state_t;

typedef struct leguily_frame_memory {

    leguily_frame_state_t leguily_frame_state;
    uint8_t leguily_frame_id;
    uint8_t leguily_frame_type;
    uint8_t leguily_frame_length_payload;
    uint8_t leguily_frame_received[LEGUILY_LENGTH_FRAME];
    uint8_t leguily_payload[LEGUILY_MAX_LENGTH_PAYLOAD];
    uint8_t leguily_payload_cpt;

} leguily_frame_memory_t;

/**
 * @brief  Calcule le CRC-8 (polynôme 0x07, valeur de départ 0x00) d'une suite d'octets.
 *
 * Dans une trame, le CRC couvre les octets de l'ID jusqu'à la fin du payload (le SOF est exclu).
 *
 * @param  octet   Adresse du premier octet à couvrir (lu, jamais modifié)
 * @param  number  Nombre d'octets à couvrir
 * @return Le CRC-8 calculé
 */
uint8_t leguily_crc8(const uint8_t *octet, uint16_t number);

uint8_t leguily_build_frame(uint8_t id_module, leguily_type_message_t type_message, const uint8_t *payload, uint8_t length_payload, uint8_t *frame,
                            uint8_t length_frame);

#ifdef __cplusplus
}
#endif

#endif /* LEGUILY_FRAME_H */

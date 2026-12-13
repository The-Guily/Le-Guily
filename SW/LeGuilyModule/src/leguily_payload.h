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

#ifndef LEGUILY_PAYLOAD_H /* protection contre la double inclusion */
#define LEGUILY_PAYLOAD_H

#include "leguily_protocol.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus /* vrai seulement quand un compilateur C++ lit ce fichier */
extern "C" {
#endif

void leguily_put_u16(uint8_t *payload, uint16_t value);
uint16_t leguily_get_u16(const uint8_t *payload);
void leguily_put_float(uint8_t *payload, float value);
float leguily_get_float(const uint8_t *payload);

#ifdef __cplusplus
}
#endif

#endif /* LEGUILY_PAYLOAD_H */

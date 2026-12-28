/**
 * @file
 * @brief  Contenu des messages du protocole LeGuily-Module
 *
 * écriture et lecture des valeurs dans les données d'une trame.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "leguily_payload.h"

#include <string.h>

void leguily_put_u16(uint8_t *payload, uint16_t value) {

    payload[0] = value & 0xFF;
    payload[1] = (value >> 8) & 0xFF;
}

uint16_t leguily_get_u16(const uint8_t *payload) {
    return ((uint16_t)payload[1] << 8) | payload[0];
}

void leguily_put_float(uint8_t *payload, float value) {

    uint32_t bits;
    memcpy(&bits, &value, 4);

    payload[0] = bits & 0xFF;
    payload[1] = (bits >> 8) & 0xFF;
    payload[2] = (bits >> 16) & 0xFF;
    payload[3] = (bits >> 24) & 0xFF;
}

float leguily_get_float(const uint8_t *payload) {

    uint32_t bits;
    float value;

    bits = payload[3];
    bits = (bits << 8) | payload[2];
    bits = (bits << 8) | payload[1];
    bits = (bits << 8) | payload[0];

    memcpy(&value, &bits, 4);

    return value;
}

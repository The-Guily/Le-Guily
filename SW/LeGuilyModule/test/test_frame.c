/**
 * @file
 * @brief  Tests du CRC, de la construction et du décodage des trames (tourne sur PC, sans carte)
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "leguily_frame.h"

/* Trame de référence : heartbeat du module 0x22, CRC écrit à la main */
static const uint8_t HEARTBEAT[] = {0xAA, 0x22, 0x01, 0x00, 0x80};

/* Donne tous les octets au décodeur et renvoie le nombre de trames acceptées */
static int feed(leguily_frame_memory_t *decoder, const uint8_t *bytes, size_t length) {

    int accepted = 0;

    for (size_t i = 0; i < length; i++) {
        if (leguily_received_byte(decoder, bytes[i])) {
            accepted++;
        }
    }
    return accepted;
}

/* Valeur de contrôle officielle du CRC-8 (polynôme 0x07, départ 0x00) */
static void test_crc_reference(void) {

    assert(leguily_crc8((const uint8_t *)"123456789", 9) == 0xF4);
    printf("OK : CRC de reference\n");
}

/* true uniquement au dernier octet, et contenu bien rangé */
static void test_trame_valide(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);

    for (size_t i = 0; i < sizeof(HEARTBEAT); i++) {
        bool is_last = (i == sizeof(HEARTBEAT) - 1);
        assert(leguily_received_byte(&decoder, HEARTBEAT[i]) == is_last);
    }

    assert(decoder.leguily_frame_received[LEGUILY_FRAME_POS_ID] == 0x22);
    assert(decoder.leguily_frame_received[LEGUILY_FRAME_POS_TYPE] == LEGUILY_MSG_HEARTBEAT);
    assert(decoder.leguily_frame_received[LEGUILY_FRAME_POS_LENGTH] == 0);
    printf("OK : trame valide\n");
}

/* Un CRC faux est refusé, et la trame suivante est bien reçue */
static void test_crc_faux(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);
    const uint8_t bad[] = {0xAA, 0x22, 0x01, 0x00, 0x81};

    assert(feed(&decoder, bad, sizeof(bad)) == 0);
    assert(feed(&decoder, HEARTBEAT, sizeof(HEARTBEAT)) == 1);
    printf("OK : CRC faux\n");
}

/* Une longueur de 33 dépasse le maximum (32) : la trame est abandonnée */
static void test_longueur_trop_grande(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);
    const uint8_t bytes[] = {0xAA, 0x22, 0x02, 33};

    assert(feed(&decoder, bytes, sizeof(bytes)) == 0);
    assert(decoder.leguily_frame_state == LEGUILY_WAITING_SOF);
    printf("OK : longueur trop grande\n");
}

/* Les octets reçus avant le 0xAA sont ignorés */
static void test_octets_parasites(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);
    const uint8_t noise[] = {0x00, 0xFF, 0x12, 0x80};

    assert(feed(&decoder, noise, sizeof(noise)) == 0);
    assert(feed(&decoder, HEARTBEAT, sizeof(HEARTBEAT)) == 1);
    printf("OK : octets parasites\n");
}

/* Un 0xAA dans les données ne doit pas être pris pour un début de trame */
static void test_aa_dans_les_donnees(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);
    const uint8_t payload[] = {0x01, 0xAA, 0xAA, 0x02, 0x03};
    uint8_t frame[LEGUILY_LENGTH_FRAME];

    uint8_t length = leguily_build_frame(0x22, LEGUILY_MSG_SENSOR_VALUE, payload, sizeof(payload), frame, sizeof(frame));

    assert(length == LEGUILY_HEADER_SIZE + sizeof(payload) + LEGUILY_CRC_SIZE);
    assert(feed(&decoder, frame, length) == 1);
    assert(memcmp(&decoder.leguily_frame_received[LEGUILY_HEADER_SIZE], payload, sizeof(payload)) == 0);
    printf("OK : 0xAA dans les donnees\n");
}

/* La plus grande trame autorisée (32 octets de données) passe */
static void test_longueur_maximale(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);
    uint8_t payload[LEGUILY_MAX_LENGTH_PAYLOAD];
    uint8_t frame[LEGUILY_LENGTH_FRAME];

    for (uint8_t i = 0; i < sizeof(payload); i++) {
        payload[i] = i;
    }

    uint8_t length = leguily_build_frame(0x22, LEGUILY_MSG_SENSOR_VALUE, payload, sizeof(payload), frame, sizeof(frame));

    assert(length == LEGUILY_LENGTH_FRAME);
    assert(feed(&decoder, frame, length) == 1);
    assert(memcmp(&decoder.leguily_frame_received[LEGUILY_HEADER_SIZE], payload, sizeof(payload)) == 0);
    printf("OK : longueur maximale\n");
}

/* Trame coupée : la trame suivante est perdue (limite connue), puis le décodeur se recale */
static void test_trame_coupee(void) {

    leguily_frame_memory_t decoder;
    leguily_init_frame(&decoder);
    const uint8_t cut[] = {0xAA, 0x21, 0x02, 5, 0x01, 0x02}; /* annonce 5 octets, n'en envoie que 2 */

    assert(feed(&decoder, cut, sizeof(cut)) == 0);
    assert(feed(&decoder, HEARTBEAT, sizeof(HEARTBEAT)) == 0);
    assert(feed(&decoder, HEARTBEAT, sizeof(HEARTBEAT)) == 1);
    printf("OK : trame coupee\n");
}

/* leguily_build_frame produit la trame de référence et refuse les demandes impossibles */
static void test_construction(void) {

    const uint8_t payload[LEGUILY_MAX_LENGTH_PAYLOAD + 1] = {0};
    uint8_t frame[LEGUILY_LENGTH_FRAME];

    assert(leguily_build_frame(0x22, LEGUILY_MSG_HEARTBEAT, NULL, 0, frame, sizeof(frame)) == sizeof(HEARTBEAT));
    assert(memcmp(frame, HEARTBEAT, sizeof(HEARTBEAT)) == 0);

    /* trop de données, données absentes, puis tableau trop petit */
    assert(leguily_build_frame(0x22, LEGUILY_MSG_SENSOR_VALUE, payload, sizeof(payload), frame, sizeof(frame)) == 0);
    assert(leguily_build_frame(0x22, LEGUILY_MSG_SENSOR_VALUE, NULL, 5, frame, sizeof(frame)) == 0);
    assert(leguily_build_frame(0x22, LEGUILY_MSG_HEARTBEAT, NULL, 0, frame, 4) == 0);
    printf("OK : construction\n");
}

int main(void) {

    test_crc_reference();
    test_trame_valide();
    test_crc_faux();
    test_longueur_trop_grande();
    test_octets_parasites();
    test_aa_dans_les_donnees();
    test_longueur_maximale();
    test_trame_coupee();
    test_construction();

    printf("\nTous les tests sont passes\n");
    return 0;
}

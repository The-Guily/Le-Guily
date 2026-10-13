/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : battery.h
 *  Rôle    : Mesure de la batterie
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include <stdint.h>

int battery_init(void);
int battery_read_mv(int32_t *mv);
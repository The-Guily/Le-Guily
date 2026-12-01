/**
 * @file
 * @brief  Driver batterie
 * 
 * mesure de la tension par l'ADC.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */
#pragma once

#include <stdint.h>

int battery_init(void);
int battery_read_mv(int32_t *mv);
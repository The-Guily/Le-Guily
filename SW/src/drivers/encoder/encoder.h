/**
 * @file
 * @brief  Driver encodeurs
 *
 * lit l'angle des deux roues avec les décodeurs en quadrature (qdec0, qdec1).
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef ENCODER_H
#define ENCODER_H

int encoder_read(float *left_deg, float *right_deg);
int encoder_init(void);

#endif

/**
 * @file
 * @brief  Driver watchdog
 *
 * redémarre la carte si la boucle de contrôle se bloque plus de 100 ms.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef WATCHDOG_H
#define WATCHDOG_H

int watchdog_init(void);

int watchdog_feed(void);

#endif

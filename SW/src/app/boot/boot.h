/**
 * @file
 * @brief  Démarrage
 *
 * feu vert donné par main aux threads une fois les drivers indispensables prêts.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef BOOT_H
#define BOOT_H

#include <stdbool.h>

/** Appelé par main une fois les drivers indispensables initialisés. */
void boot_done(bool drivers_ok);

/** Attend boot_done. Renvoie faux si un driver indispensable est en panne. */
bool boot_wait(void);

#endif

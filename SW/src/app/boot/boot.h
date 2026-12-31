#ifndef BOOT_H
#define BOOT_H

#include <stdbool.h>

/** Appelé par main une fois les drivers indispensables initialisés. */
void boot_done(bool drivers_ok);

/** Attend boot_done. Renvoie faux si un driver indispensable est en panne. */
bool boot_wait(void);

#endif
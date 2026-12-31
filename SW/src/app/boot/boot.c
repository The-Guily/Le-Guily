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

#include "boot.h"
#include <zephyr/kernel.h>

K_SEM_DEFINE(boot_ready, 0, 1);

static bool all_ok;

void boot_done(bool drivers_ok) {

    all_ok = drivers_ok;
    k_sem_give(&boot_ready);
}

bool boot_wait(void) {

    k_sem_take(&boot_ready, K_FOREVER);
    k_sem_give(&boot_ready);
    return all_ok;
}

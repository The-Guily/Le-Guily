/**
 * @file
 * @brief  Enregistrement automatique des drivers
 *
 * LEGUILY_DRIVER_DEFINE ajoute un driver à la table que main.c initialise au démarrage.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef DRIVER_INIT_H
#define DRIVER_INIT_H

#include <zephyr/sys/iterable_sections.h>
#include <stdbool.h>

struct leguily_driver {
    const char *name;
    int (*init)(void);
    int (*self_test)(void);
    bool critical;
};

#define LEGUILY_DRIVER_DEFINE(_name, _init, _self_test)                                                                                              \
    const STRUCT_SECTION_ITERABLE(leguily_driver, driver_##_name) = {.name = #_name, .init = _init, .self_test = _self_test}

/** Comme LEGUILY_DRIVER_DEFINE, mais une panne au démarrage met le robot en défaut. */
#define LEGUILY_DRIVER_DEFINE_CRITICAL(_name, _init, _self_test)                                                                                     \
    const STRUCT_SECTION_ITERABLE(leguily_driver, driver_##_name) = {.name = #_name, .init = _init, .self_test = _self_test, .critical = true}
#endif

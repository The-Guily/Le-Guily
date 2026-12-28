/**
 * @file
 * @brief  Service ROBOT_MODE
 *
 * machine à états du robot : repos, équilibre, chute, défaut, batterie faible.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef ROBOT_MODE_H
#define ROBOT_MODE_H

#include <stdbool.h>

/** États du robot. Numéros attendus par dashboard/leguily/protocol.py : ne pas les changer. */
typedef enum {
    ROBOT_IDLE = 0,
    ROBOT_BALANCE = 1,
    ROBOT_FALLEN = 2,
    ROBOT_FAULT = 3,
    ROBOT_LOW_BATTERY = 4,
} robot_mode_t;

/** Ce que le robot constate à cet instant. */
struct robot_events {
    bool fault;
    bool battery_low;
    bool fallen;
    bool can_start;
};

/** Calcule le prochain état à partir de l'état actuel et des événements. */
robot_mode_t robot_mode_next(robot_mode_t mode, const struct robot_events *ev);

#endif
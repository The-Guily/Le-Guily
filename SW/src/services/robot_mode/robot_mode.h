#ifndef ROBOT_MODE_H
#define ROBOT_MODE_H

#include <stdbool.h>

/** États du robot. Numéros attendus par le_guily.html : ne pas les changer. */
typedef enum {
    ROBOT_IDLE = 0,        // repos
    ROBOT_BALANCE = 1,     // équilibre
    ROBOT_FALLEN = 2,      // chute
    ROBOT_FAULT = 3,       // défaut
    ROBOT_LOW_BATTERY = 4, // batterie faible
} robot_mode_t;

/** Ce que le robot constate à cet instant. */
struct robot_events {
    bool fault;       // panne IMU, moteur ou watchdog
    bool battery_low; // batterie trop faible
    bool fallen;      // angle trop grand
    bool can_start;   // tenu droit et immobile
};

/** Calcule le prochain état à partir de l'état actuel et des événements. */
robot_mode_t robot_mode_next(robot_mode_t mode, const struct robot_events *ev);

#endif /* ROBOT_MODE_H */
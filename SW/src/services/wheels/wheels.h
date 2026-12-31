/**
 * @file
 * @brief  Service WHEELS
 *
 * calcule la position et la vitesse filtrée du robot à partir de l'angle des roues.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef WHEELS_H
#define WHEELS_H

#include <stdbool.h>

/** Position et vitesse des roues. Mettre à {0} au départ. */
struct wheel_state {
    float wheel_pos_left, wheel_pos_right; /**< rad */
    float speed_left, speed_right;         /**< rad/s, filtrées */
    float position;                        /**< m */
    float speed_wheel;                     /**< m/s */
    float last_left, last_right;           /**< derniers angles lus, en degrés */
    bool started;                          /**< faux tant qu'aucun angle n'a été reçu */
};

/** Met à jour l'état à partir des angles des roues (degrés) et du temps écoulé (s). */
void wheel_update(struct wheel_state *s, float left_deg, float right_deg, float dt);

#endif

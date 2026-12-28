/**
 * @file
 * @brief  Filtre complémentaire
 *
 * estime l'angle du robot en mélangeant le gyroscope et l'accéléromètre.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "angle.h"
#include <math.h>

void angle_init(angle_filter_t *filter, float alpha, float start_angle) {

    filter->alpha = alpha;
    filter->angle = start_angle;
}

float angle_update(angle_filter_t *filter, float accel_angle, float gyro_rate, float dt) {

    float gyro_angle = filter->angle + gyro_rate * dt;

    filter->angle = (filter->alpha * gyro_angle) + ((1.0f - filter->alpha) * accel_angle);

    return filter->angle;
}

float angle_from_accel(float forward, float vertical) {

    return atan2f(forward, vertical);
}

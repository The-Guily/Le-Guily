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

#ifndef ANGLE_H
#define ANGLE_H

typedef struct angle_filter {

    float alpha;
    float angle;

} angle_filter_t;

void angle_init(angle_filter_t *filter, float alpha, float start_angle);

float angle_update(angle_filter_t *filter, float accel_angle, float gyro_rate, float dt);

float angle_from_accel(float forward, float vertical);

#endif
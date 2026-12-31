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

#include "robot_config.h"
#include "wheels.h"

#define DEG_TO_RAD (3.14159265f / 180.0f)

static float wrap_deg(float value) {

    if (value > 180.0f) {

        value = value - 360.0f;
    } else if (value < -180.0f) {

        value = value + 360.0f;
    }

    return value;
}

void wheel_update(struct wheel_state *s, float left_deg, float right_deg, float dt) {

    if (!s->started) {

        s->last_left = left_deg;
        s->last_right = right_deg;
        s->started = true;
        return;
    }

    float delta_left = wrap_deg(s->last_left - left_deg) * DEG_TO_RAD;
    float delta_right = wrap_deg(s->last_right - right_deg) * DEG_TO_RAD;

    s->last_right = right_deg;
    s->last_left = left_deg;

    s->wheel_pos_left = s->wheel_pos_left + delta_left;
    s->wheel_pos_right = s->wheel_pos_right + delta_right;

    s->speed_left = s->speed_left + (VEL_ALPHA * (delta_left / dt - s->speed_left));
    s->speed_right = s->speed_right + (VEL_ALPHA * (delta_right / dt - s->speed_right));

    s->position = WHEEL_RADIUS_M * (s->wheel_pos_left + s->wheel_pos_right) / 2.0f;
    s->speed_wheel = WHEEL_RADIUS_M * (s->speed_left + s->speed_right) / 2.0f;
}

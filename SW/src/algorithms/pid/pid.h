/**
 * @file
 * @brief Régulateur PID
 *
 * calcule la commande des moteurs à partir de l'écart entre l'angle mesuré et l'angle voulu.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef PID_H
#define PID_H

#include <stdbool.h>

typedef struct pid_controller {

    bool first_update;
    float kp;
    float ki;
    float kd;
    float integral;
    float previous_error;
    float max_output;

} pid_controller_t;

void pid_init(pid_controller_t *pid, float kp, float ki, float kd, float max_output);

float pid_update(pid_controller_t *pid, float target, float measure, float dt);

typedef struct balance_pid {

    pid_controller_t speed;
    pid_controller_t angle;
    float target_angle;

} balance_pid_t;

float balance_pid_update(balance_pid_t *balance, float target_speed, float speed, float angle, float dt);

#endif /* PID_H */

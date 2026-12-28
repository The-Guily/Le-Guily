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

#include "pid.h"

void pid_init(pid_controller_t *pid, float kp, float ki, float kd, float max_output) {

    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;

    pid->integral = 0.0f;
    pid->previous_error = 0.0f;
    pid->max_output = max_output;
    pid->first_update = true;
}

static float clamp(float value, float limit) {

    if (value > limit) {

        value = limit;

    } else if (value < -(limit)) {
        value = -(limit);
    }
    return value;
}

float pid_update(pid_controller_t *pid, float target, float measure, float dt) {

    float error = target - measure;
    float p = error * pid->kp;

    pid->integral += pid->ki * dt * error;

    pid->integral = clamp(pid->integral, pid->max_output);

    float i = pid->integral;

    float derivative = 0.0f;

    if (!pid->first_update) {

        derivative = (error - pid->previous_error) / dt;
    }

    float d = derivative * pid->kd;

    pid->previous_error = error;
    pid->first_update = false;

    float cmd = p + i + d;

    cmd = clamp(cmd, pid->max_output);

    return cmd;
}

float balance_pid_update(balance_pid_t *balance, float target_speed, float speed, float angle, float dt) {

    balance->target_angle = pid_update(&balance->speed, target_speed, speed, dt);

    return pid_update(&balance->angle, balance->target_angle, angle, dt);
}

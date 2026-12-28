/**
 * @file
 * @brief  Service BALANCE
 *
 * calcule la commande des moteurs avec le filtre d'angle et le double PID.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "balance.h"
#include "robot_config.h"

void balance_init(balance_t *balance, float start_angle) {

    angle_init(&balance->filter, FILTER_ALPHA, start_angle);

    pid_init(&balance->pid.speed, SPEED_KP, SPEED_KI, SPEED_KD, MAX_ANGLE);

    pid_init(&balance->pid.angle, ANGLE_KP, ANGLE_KI, ANGLE_KD, MAX_CMD);

    balance->pid.target_angle = 0.0f;
}

float balance_update(balance_t *balance, float target_speed, float speed, float accel_forward, float accel_vertical, float gyro_rate, float dt) {

    float accel_angle = angle_from_accel(accel_forward, accel_vertical);

    float angle = angle_update(&balance->filter, accel_angle, gyro_rate, dt);

    return balance_pid_update(&balance->pid, target_speed, speed, angle, dt);
}

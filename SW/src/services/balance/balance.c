#include "balance.h"

#define FILTER_ALPHA 0.98f

#define SPEED_KP  0.1f
#define SPEED_KI  0.0f
#define SPEED_KD  0.0f
#define MAX_ANGLE 0.1f
#define ANGLE_KP  100.0f
#define ANGLE_KI  0.0f
#define ANGLE_KD  0.0f
#define MAX_CMD   100.0f

void balance_init(balance_t *balance, float start_angle) {

    angle_init(&balance->filter, FILTER_ALPHA, start_angle);

    pid_init(&balance->pid.speed, SPEED_KP, SPEED_KI, SPEED_KD, MAX_ANGLE);

    pid_init(&balance->pid.angle, ANGLE_KP, ANGLE_KI, ANGLE_KD, MAX_CMD);
}

float balance_update(balance_t *balance, float target_speed, float speed, float accel_forward, float accel_vertical, float gyro_rate, float dt) {

    float accel_angle = angle_from_accel(accel_forward, accel_vertical);

    float angle = angle_update(&balance->filter, accel_angle, gyro_rate, dt);

    return balance_pid_update(&balance->pid, target_speed, speed, angle, dt);
}

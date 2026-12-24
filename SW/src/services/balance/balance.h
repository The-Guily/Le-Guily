#ifndef BALANCE_H
#define BALANCE_H

#include "angle.h"
#include "pid.h"

typedef struct balance {

    angle_filter_t filter;
    balance_pid_t pid;

} balance_t;

void balance_init(balance_t *balance, float start_angle);

float balance_update(balance_t *balance, float target_speed, float speed, float accel_forward, float accel_vertical, float gyro_rate, float dt);

#endif /*BALANCE_H*/

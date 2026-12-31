/**
 * @file
 * @brief  Service SAFETY_CHECK
 *
 * règles de sécurité : chute, autorisation de départ, batterie trop faible.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "safety_check.h"
#include <math.h>
#include "robot_config.h"

bool safety_is_fallen(float angle) {

    if (fabsf(angle) <= MAX_FALL_ANGLE) {

        return false;
    }
    return true;
}

bool safety_can_start(uint32_t *hold_ms, float angle, float gyro) {

    bool upright = fabsf(angle) <= START_MAX_ANGLE;
    bool still = fabsf(gyro) <= START_MAX_GYRO;

    if (!upright || !still) {
        *hold_ms = 0;
        return false;
    }

    if (*hold_ms < START_HOLD_MS) {
        *hold_ms += CONTROL_PERIOD_MS;
    }

    return *hold_ms >= START_HOLD_MS;
}

bool safety_imu_lost(uint32_t *bad_count, const float accel[3]) {

    float sum = 0.0f;

    for (int i = 0; i < 3; i++) {
        sum += (accel[i] * accel[i]);
    }

    if (sum > (IMU_MIN_ACCEL * IMU_MIN_ACCEL)) {
        *bad_count = 0;
        return false;
    }

    (*bad_count)++;

    return *bad_count >= IMU_LOST_COUNT;
}

bool safety_battery_low(uint32_t *low_count, int32_t voltage_mv) {

    if (voltage_mv > VBAT_STOP_MV) {

        *low_count = 0;
        return false;
    }

    (*low_count)++;

    if (*low_count < VBAT_LOW_COUNT) {

        return false;

    } else {

        return true;
    }
}

bool safety_battery_stale(uint32_t now_ms, uint32_t last_ms) {

    if ((now_ms - last_ms) > BATTERY_TIMEOUT_MS) {

        return true;

    } else {

        return false;
    }
}

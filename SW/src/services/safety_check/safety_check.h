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

#ifndef SAFETY_CHECK_H
#define SAFETY_CHECK_H

#include <stdbool.h>
#include <stdint.h>

bool safety_is_fallen(float angle);

/**
 * Vrai si le robot est resté droit et immobile pendant START_HOLD_MS.
 * hold_ms : durée déjà tenue, conservée par l'appelant (0 au départ).
 */
bool safety_can_start(uint32_t *hold_ms, float angle, float gyro);

/**
 * Vrai après VBAT_LOW_COUNT mesures d'affilée sous VBAT_STOP_MV.
 * low_count : nombre de mesures basses, conservé par l'appelant (0 au départ).
 */
bool safety_battery_low(uint32_t *low_count, int32_t voltage_mv);

/**
 * Vrai après IMU_LOST_COUNT mesures d'affilée sous IMU_MIN_ACCEL.
 * bad_count : nombre de mauvaises mesures, conservé par l'appelant (0 au départ).
 */
bool safety_imu_lost(uint32_t *bad_count, const float accel[3]);

/** Vrai si la dernière mesure de batterie date de plus de BATTERY_TIMEOUT_MS. */
bool safety_battery_stale(uint32_t now_ms, uint32_t last_ms);

#endif

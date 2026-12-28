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

#endif /* SAFETY_CHECK_H */

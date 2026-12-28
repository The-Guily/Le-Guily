#ifndef SAFETY_CHECK_H
#define SAFETY_CHECK_H

#include <stdbool.h>
#include <stdint.h>

bool safety_is_fallen(float angle);

bool safety_can_start(uint32_t *hold_ms, float angle, float gyro);

#endif /* SAFETY_CHECK_H */

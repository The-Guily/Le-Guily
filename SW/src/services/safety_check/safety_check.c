#include "safety_check.h"
#include <math.h>

#define MAX_FALL_ANGLE 0.5f // rad, à régler sur le robot

bool safety_is_fallen(float angle) {

    if (fabsf(angle) <= MAX_FALL_ANGLE) {

        return false;
    }
    return true;
}

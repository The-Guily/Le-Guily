#include "safety_check.h"
#include <math.h>
#include "robot_config.h"

bool safety_is_fallen(float angle) {

    if (fabsf(angle) <= MAX_FALL_ANGLE) {

        return false;
    }
    return true;
}

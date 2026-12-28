#include "robot_mode.h"

robot_mode_t robot_mode_next(robot_mode_t mode, const struct robot_events *ev) {

    // le plus grave d'abord
    if (mode == ROBOT_FAULT || ev->fault) {
        return ROBOT_FAULT;
    }

    if (mode == ROBOT_LOW_BATTERY || ev->battery_low) {
        return ROBOT_LOW_BATTERY;
    }

    if (mode == ROBOT_BALANCE && ev->fallen) {
        return ROBOT_FALLEN;
    }

    if ((mode == ROBOT_IDLE || mode == ROBOT_FALLEN) && ev->can_start && !ev->fallen) {
        return ROBOT_BALANCE;
    }

    return mode;
}

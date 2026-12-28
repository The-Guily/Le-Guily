#ifndef CHANNELS_H
#define CHANNELS_H

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/zbus/zbus.h>
#include "robot_mode.h"

/** État du robot. Publié par control uniquement. */
struct robot_state {
    float angle; // rad
    float speed; // m/s
    float cmd;   // -100 à 100
    robot_mode_t mode;
};

/** Batterie. Publié par safety uniquement. */
struct battery_state {
    int32_t voltage_mv; // tension moyenne, 0 = pas encore mesurée
    bool low;
};

ZBUS_CHAN_DECLARE(battery_chan);

ZBUS_CHAN_DECLARE(robot_state_chan);

#endif /* CHANNELS_H */

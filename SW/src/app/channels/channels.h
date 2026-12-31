/**
 * @file
 * @brief  Canaux zbus
 *
 * données partagées entre les threads : état du robot et batterie.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef CHANNELS_H
#define CHANNELS_H

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/zbus/zbus.h>
#include "robot_mode.h"

/** État du robot. Publié par control uniquement. */
struct robot_state {
    float angle;
    float speed;
    float cmd;
    robot_mode_t mode;
};

/** Batterie. Publié par safety uniquement. */
struct battery_state {
    int32_t voltage_mv;
    bool low;
    uint32_t time_ms;
};

ZBUS_CHAN_DECLARE(battery_chan);

ZBUS_CHAN_DECLARE(robot_state_chan);

#endif

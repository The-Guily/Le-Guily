#include "channels.h"
#include <zephyr/kernel.h>

extern const k_tid_t thread_control_id; // créé dans control.c
extern const k_tid_t thread_safety_id;  // créé dans safety.c

// Seul le thread control a le droit de publier
static bool only_control(const void *msg, size_t size) {

    return k_current_get() == thread_control_id;
}

static bool only_safety(const void *msg, size_t size) {

    return k_current_get() == thread_safety_id;
}

ZBUS_CHAN_DEFINE(battery_chan, struct battery_state, only_safety, NULL, ZBUS_OBSERVERS_EMPTY, ZBUS_MSG_INIT(0));

ZBUS_CHAN_DEFINE(robot_state_chan, struct robot_state, only_control, NULL, ZBUS_OBSERVERS_EMPTY, ZBUS_MSG_INIT(0));

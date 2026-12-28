/**
 * @file
 * @brief  Exemple de module : à copier pour créer le sien
 */

#include "driver_init.h"
#include "priorities.h"
#include <zephyr/kernel.h>
#include "channels.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(exemple, LOG_LEVEL_INF);

// Appelée une fois au démarrage. Renvoie 0 si tout va bien.
static int exemple_init(void) {

    return 0;
}

// Tourne en boucle, en parallèle du robot.
static void thread_exemple(void *p1, void *p2, void *p3) {

    while (1) {

        struct robot_state state;

        if (zbus_chan_read(&robot_state_chan, &state, K_MSEC(10)) == 0) {

            LOG_INF("angle : %d mrad, etat : %d", (int)(state.angle * 1000.0f), state.mode);
        }
        k_msleep(5000); // une pause est obligatoire
    }
}

LEGUILY_DRIVER_DEFINE(exemple, exemple_init, NULL);
K_THREAD_DEFINE(thread_exemple_id, STACK_SIZE, thread_exemple, NULL, NULL, NULL, PRIORITY_USER, 0, 0);

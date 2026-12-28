/**
 * @file
 * @brief  Fonctionnement interne d'un module d'extension
 *
 * présentation à la base, heartbeats, autorisations et envoi des messages.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "leguily_module.h"
#include "leguily_frame.h"
#include "leguily_payload.h"
#include "leguily_protocol.h"
#include <stdint.h>
#include <string.h>

void leguily_module_init(leguily_module_t *module, uint8_t id, leguily_impact_class_t impact_class, const char *name, leguily_send_fn_t send) {

    module->id = id;
    module->impact_class = impact_class;
    module->name = name;
    module->send = send;
    module->info_sent = false;
    module->last_heartbeat_send_ms = 0;
    module->last_heartbeat_received_ms = 0;
    module->module_grant = false;
    module->grant_start_ms = 0;
    module->grant_duration_ms = 0;
    module->request_sent = false;
    module->cmd = NULL;
    module->max_speed_grant = 0;
    module->last_deny_reason = 0;
    module->last_revoke_reason = 0;
    module->last_robot_speed = 0;
    module->last_robot_angle = 0;
    module->last_robot_battery = 0;
    module->last_request_ms = 0;
    module->base_heard = false;
    module->request_period_ms = LEGUILY_REQUEST_PERIOD_MS;
}

static void send_frame(leguily_module_t *module, leguily_type_message_t type, const uint8_t *payload, uint8_t length) {

    uint8_t frame[LEGUILY_LENGTH_FRAME];

    uint8_t frame_length = leguily_build_frame(module->id, type, payload, length, frame, LEGUILY_LENGTH_FRAME);

    if (frame_length != 0) {

        module->send(frame, frame_length);
    }
}

void leguily_module_update(leguily_module_t *module, uint32_t now_ms) {

    if (module->info_sent == false) {

        uint8_t payload[LEGUILY_MAX_LENGTH_PAYLOAD];
        uint8_t name_length;

        payload[0] = module->impact_class;
        payload[1] = LEGUILY_PROTOCOL_VERSION;

        if (strlen(module->name) > LEGUILY_MAX_NAME_LENGTH) {

            name_length = LEGUILY_MAX_NAME_LENGTH;
        } else {

            name_length = strlen(module->name);
        }

        memcpy(&payload[2], module->name, name_length);

        send_frame(module, LEGUILY_MSG_MODULE_INFO, payload, 2 + name_length);
        module->info_sent = true;
        module->last_heartbeat_send_ms = now_ms;
    } else if ((now_ms - module->last_heartbeat_send_ms) >= LEGUILY_HEARTBEAT_PERIOD_MS) {

        send_frame(module, LEGUILY_MSG_HEARTBEAT, NULL, 0);
        module->last_heartbeat_send_ms = now_ms;
    }
}

void leguily_module_on_command(leguily_module_t *module, leguily_command_fn_t on_command) {

    module->cmd = on_command;
}

static void handle_refusal(leguily_module_t *module, uint8_t reason) {

    module->module_grant = false;

    if (reason == LEGUILY_REASON_UNKNOWN_MODULE) {
        module->info_sent = false;
    }

    if ((reason == LEGUILY_REASON_BATTERY) || (reason == LEGUILY_REASON_POWER_OFF)) {
        module->request_period_ms = LEGUILY_REQUEST_SLOW_PERIOD_MS;
    } else {
        module->request_period_ms = LEGUILY_REQUEST_PERIOD_MS;
    }
}

void leguily_module_receive(leguily_module_t *module, leguily_type_message_t type, const uint8_t *payload, uint8_t length, uint32_t now_ms) {

    switch (type) {

        case LEGUILY_MSG_HEARTBEAT:

            if (length == LEGUILY_PAYLOAD_SIZE_HEARTBEAT) {

                module->last_heartbeat_received_ms = now_ms;
                module->base_heard = true;
            }

            break;
        case LEGUILY_MSG_ACTION_GRANT:

            if (length == LEGUILY_PAYLOAD_SIZE_GRANT) {

                module->module_grant = true;
                module->grant_start_ms = now_ms;
                module->request_period_ms = LEGUILY_REQUEST_PERIOD_MS;
                module->grant_duration_ms = leguily_get_u16(&payload[0]);
                module->max_speed_grant = payload[2];
            }

            break;
        case LEGUILY_MSG_ACTION_DENY:

            if (length == LEGUILY_PAYLOAD_SIZE_DENY) {

                module->module_grant = false;
                module->last_deny_reason = payload[0];
                handle_refusal(module, payload[0]);
            }

            break;
        case LEGUILY_MSG_ACTION_REVOKE:

            if (length == LEGUILY_PAYLOAD_SIZE_REVOKE) {

                module->module_grant = false;
                module->last_revoke_reason = payload[0];
                handle_refusal(module, payload[0]);
            }

            break;
        case LEGUILY_MSG_ACTUATOR_CMD:

            if ((length == LEGUILY_PAYLOAD_SIZE_ACTUATOR_CMD) && (module->cmd != 0)) {

                module->cmd(payload[0], leguily_get_float(&payload[1]));
            }

            break;
        case LEGUILY_MSG_ROBOT_STATE:

            if (length == LEGUILY_PAYLOAD_SIZE_ROBOT_STATE) {

                module->last_robot_angle = leguily_get_float(&payload[0]);
                module->last_robot_speed = leguily_get_float(&payload[4]);
                module->last_robot_battery = leguily_get_u16(&payload[8]);
            }

            break;
        default:
            break;
    }
}

static void send_request_if_allowed(leguily_module_t *module, uint32_t now_ms) {

    if ((module->request_sent == false) || ((now_ms - module->last_request_ms) >= module->request_period_ms)) {
        send_frame(module, LEGUILY_MSG_ACTION_REQUEST, NULL, 0);
        module->last_request_ms = now_ms;
        module->request_sent = true;
    }
}

bool leguily_module_request_action(leguily_module_t *module, uint32_t now_ms) {

    if (!leguily_module_base_alive(module, now_ms)) {

        module->module_grant = false;
    }

    if ((module->module_grant == true) && ((now_ms - module->grant_start_ms) >= module->grant_duration_ms)) {
        module->module_grant = false;
    }

    if (module->module_grant == true) {

        if ((now_ms - module->grant_start_ms) + LEGUILY_RENEW_MARGIN_MS >= module->grant_duration_ms) {
            send_request_if_allowed(module, now_ms);
        }
        return true;
    }
    send_request_if_allowed(module, now_ms);
    return false;
}

bool leguily_module_base_alive(const leguily_module_t *module, uint32_t now_ms) {

    if (((now_ms - module->last_heartbeat_received_ms) < LEGUILY_TIMEOUT_MS) && (module->base_heard == true)) {

        return true;
    }
    return false;
}

void leguily_module_send_value(leguily_module_t *module, uint8_t channel, float value) {

    uint8_t payload[LEGUILY_PAYLOAD_SIZE_SENSOR_VALUE];

    payload[0] = channel;
    leguily_put_float(&payload[1], value);

    send_frame(module, LEGUILY_MSG_SENSOR_VALUE, payload, LEGUILY_PAYLOAD_SIZE_SENSOR_VALUE);
}

void leguily_module_send_motion(leguily_module_t *module, float speed, float rotation) {

    uint8_t payload[LEGUILY_PAYLOAD_SIZE_MOTION_CMD];

    leguily_put_float(&payload[0], speed);
    leguily_put_float(&payload[4], rotation);

    send_frame(module, LEGUILY_MSG_MOTION_CMD, payload, LEGUILY_PAYLOAD_SIZE_MOTION_CMD);
}

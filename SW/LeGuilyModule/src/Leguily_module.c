
#include "leguily_module.h"
#include "leguily_frame.h"
#include "leguily_payload.h"
#include "leguily_protocol.h"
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
    module->module_end_grant_ms = 0;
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

void leguily_module_receive(leguily_module_t *module, leguily_type_message_t type, const uint8_t *payload, uint8_t length, uint32_t now_ms) {

    switch (type) {

        case LEGUILY_MSG_HEARTBEAT:

            module->last_heartbeat_received_ms = now_ms;
            break;
        case LEGUILY_MSG_ACTION_GRANT:

            module->module_grant = true;
            module->module_end_grant_ms = now_ms + LEGUILY_TIMEOUT_MS;
            module->max_speed_grant = leguily_get_u16(payload);

            break;
        case LEGUILY_MSG_ACTION_DENY:

            module->module_grant = false;
            module->last_deny_reason = leguily_get_float(payload);

            break;
        case LEGUILY_MSG_ACTION_REVOKE:

            module->module_grant = false;
            module->last_revoke_reason = leguily_get_float(payload);

            break;
        case LEGUILY_MSG_ACTUATOR_CMD:

            module->cmd(leguily_get_u16(&payload[0]), leguily_get_float(&payload[1]));

            break;
        case LEGUILY_MSG_ROBOT_STATE:

            module->last_robot_angle;
            module->last_robot_battery;
            module->last_robot_speed;

            break;
        default:
            break;
    }
}

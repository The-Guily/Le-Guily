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

#ifndef LEGUILY_MODULE_H
#define LEGUILY_MODULE_H

#include <stdbool.h>
#include <stdint.h>

#include "leguily_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*leguily_send_fn_t)(const uint8_t *data, uint8_t length);

typedef void (*leguily_command_fn_t)(uint8_t cmd, float value);

typedef struct leguily_module {
    uint8_t id;
    leguily_impact_class_t impact_class;
    const char *name;
    leguily_send_fn_t send;
    bool info_sent;
    uint32_t last_heartbeat_send_ms;
    uint32_t last_heartbeat_received_ms;
    bool module_grant;
    uint32_t grant_start_ms;
    uint16_t grant_duration_ms;
    bool request_sent;
    uint8_t max_speed_grant;
    uint8_t last_deny_reason;
    uint8_t last_revoke_reason;
    float last_robot_speed;
    float last_robot_angle;
    uint16_t last_robot_battery;
    leguily_command_fn_t cmd;
    uint32_t last_request_ms;
    bool base_heard;
    uint16_t request_period_ms;

} leguily_module_t;

void leguily_module_init(leguily_module_t *module, uint8_t id, leguily_impact_class_t impact_class,
                         const char *name, leguily_send_fn_t send);
void leguily_module_update(leguily_module_t *module, uint32_t now_ms);
void leguily_module_on_command(leguily_module_t *module, leguily_command_fn_t cmd);
void leguily_module_receive(leguily_module_t *module, leguily_type_message_t type, const uint8_t *payload, uint8_t length, uint32_t now_ms);
bool leguily_module_request_action(leguily_module_t *module, uint32_t now_ms);
bool leguily_module_base_alive(const leguily_module_t *module, uint32_t now_ms);
void leguily_module_send_value(leguily_module_t *module, uint8_t channel, float value);
void leguily_module_send_motion(leguily_module_t *module, float speed, float rotation);


#ifdef __cplusplus
}
#endif

#endif

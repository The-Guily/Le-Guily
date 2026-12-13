

#ifndef LEGUILY_MODULE_H /* protection contre la double inclusion */
#define LEGUILY_MODULE_H

#include <stdbool.h>
#include <stdint.h>

#include "leguily_protocol.h"

#ifdef __cplusplus /* vrai seulement quand un compilateur C++ lit ce fichier */
extern "C" {
#endif

typedef void (*leguily_send_fn_t)(const uint8_t *data, uint8_t length);

typedef void (*onCommand_t)(uint8_t cmd, float value);

typedef struct leguily_module {
    uint8_t id;
    leguily_impact_class_t impact_class;
    const char *name;
    leguily_send_fn_t send;
    bool info_sent;
    uint32_t last_heartbeat_send_ms;
    uint32_t last_heartbeat_received_ms;
    bool module_grant;
    uint32_t module_end_grant_ms;
    uint16_t max_speed_grant;
    uint8_t last_deny_reason;
    uint8_t last_revoke_reason;
    uint8_t last_robot_speed;
    uint8_t last_robot_angle;
    uint8_t last_robot_battery;

    onCommand_t cmd;

} leguily_module_t;

void leguily_module_init(leguily_module_t *module, uint8_t id, leguily_impact_class_t impact_class,
                         const char *name, leguily_send_fn_t send);
void leguily_module_update(leguily_module_t *module, uint32_t now_ms);


#ifdef __cplusplus
}
#endif

#endif /* LEGUILY_MODULE_H */

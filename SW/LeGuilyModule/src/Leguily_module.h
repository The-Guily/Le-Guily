
#include <stdbool.h>
#include <stdint.h>

#include "leguily_protocol.h"

typedef void (*leguily_send_fn_t)(const uint8_t *data, uint8_t length);

typedef struct leguily_module {
    uint8_t id;
    leguily_impact_class_t impact_class;
    const char *name;
    leguily_send_fn_t send;
    bool info_sent;
    uint32_t last_heartbeat_ms;
} leguily_module_t;

void leguily_module_init(leguily_module_t *module, uint8_t id, leguily_impact_class_t impact_class,
                         const char *name, leguily_send_fn_t send);
void leguily_module_update(leguily_module_t *module, uint32_t now_ms);
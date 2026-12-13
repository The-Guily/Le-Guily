
#include "leguily_module.h"
#include "leguily_frame.h"
#include "leguily_payload.h"
#include <string.h>

void leguily_module_init(leguily_module_t *module, uint8_t id, leguily_impact_class_t impact_class, const char *name, leguily_send_fn_t send) {

    module->id = id;
    module->impact_class = impact_class;
    module->name = name;
    module->send = send;
    module->info_sent = false;
    module->last_heartbeat_ms = 0;
}

static void send_frame(leguily_module_t *module, leguily_type_message_t type, const uint8_t *payload, uint8_t length) {
    /* À FAIRE : construire la trame avec leguily_build_frame
                 dans un tableau local de LEGUILY_LENGTH_FRAME octets,
                 puis appeler module->send(trame, taille) */
}

void leguily_module_update(leguily_module_t *module, uint32_t now_ms) {
    /* À FAIRE 1 : si info_sent est false →
                   construire le payload de MODULE_INFO (classe, version, nom),
                   l'envoyer avec send_frame, mettre info_sent à true,
                   et noter now_ms dans last_heartbeat_ms */

    /* À FAIRE 2 : sinon, si au moins LEGUILY_HEARTBEAT_PERIOD_MS se sont écoulées
                   depuis last_heartbeat_ms →
                   envoyer un HEARTBEAT (payload vide),
                   et noter now_ms dans last_heartbeat_ms */
}

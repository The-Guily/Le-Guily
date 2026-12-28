/**
 * @file
 * @brief  Librairie Arduino LeGuily-Module : implémentation de la classe LeGuilyModule
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "LeGuilyModule.h"

/* ===== Les membres partagés (static) doivent être créés une fois, ici ===== */
LeGuilyModule *LeGuilyModule::_modules[LEGUILY_MAX_MODULES];
uint8_t LeGuilyModule::_moduleCount = 0;
leguily_frame_memory_t LeGuilyModule::_decoder;
bool LeGuilyModule::_serialStarted = false;

/* ===== Méthodes publiques ===== */

void LeGuilyModule::begin(uint8_t id, leguily_impact_class_t impactClass, const char *name) {

    /* 1. Préparer l'état C de ce module ; sendBytes servira à envoyer ses trames */
    leguily_module_init(&_core, id, impactClass, name, sendBytes);

    /* 2. Démarrer le port série et le décodeur une seule fois, même s'il y a plusieurs modules */
    if (_serialStarted == false) {
        Serial2.begin(LEGUILY_BAUDRATE, SERIAL_8N1, LEGUILY_UART_RX_PIN, LEGUILY_UART_TX_PIN);
        leguily_init_frame(&_decoder);
        _serialStarted = true;
    }

    /* 3. Inscrire ce module dans la liste, s'il n'y est pas déjà et s'il reste de la place */
    for (uint8_t i = 0; i < _moduleCount; i++) {
        if (_modules[i] == this) {
            return;
        }
    }
    if (_moduleCount < LEGUILY_MAX_MODULES) {
        _modules[_moduleCount] = this;
        _moduleCount++;
    }
}

void LeGuilyModule::update() {

    pollSerial();                            /* lire ce que la base a envoyé */
    leguily_module_update(&_core, millis()); /* MODULE_INFO puis heartbeats */
}

void LeGuilyModule::sendValue(uint8_t channel, float value) {
    leguily_module_send_value(&_core, channel, value);
}

void LeGuilyModule::sendMotion(float speed, float rotation) {
    leguily_module_send_motion(&_core, speed, rotation);
}

bool LeGuilyModule::requestAction() {
    return leguily_module_request_action(&_core, millis());
}

bool LeGuilyModule::isConnected() {
    return leguily_module_base_alive(&_core, millis());
}

void LeGuilyModule::onCommand(leguily_command_fn_t callback) {
    leguily_module_on_command(&_core, callback);
}

/* ===== Méthodes privées partagées ===== */

void LeGuilyModule::sendBytes(const uint8_t *data, uint8_t length) {
    Serial2.write(data, length);
}

void LeGuilyModule::pollSerial() {

    /* Traiter tous les octets arrivés depuis le dernier appel */
    while (Serial2.available() > 0) {

        uint8_t byte_received = (uint8_t)Serial2.read();

        /* Le décodeur renvoie true seulement quand une trame complète et valide est arrivée */
        if (leguily_received_byte(&_decoder, byte_received)) {

            const uint8_t *frame = _decoder.leguily_frame_received;
            uint8_t id = frame[LEGUILY_FRAME_POS_ID];
            leguily_type_message_t type = (leguily_type_message_t)frame[LEGUILY_FRAME_POS_TYPE];
            uint8_t length = frame[LEGUILY_FRAME_POS_LENGTH];
            const uint8_t *payload = &frame[LEGUILY_HEADER_SIZE];
            uint32_t now_ms = millis();

            /* Donner la trame au module concerné, ou à tous si l'ID vaut 0xFF */
            for (uint8_t i = 0; i < _moduleCount; i++) {

                LeGuilyModule *module = _modules[i];

                if ((id == LEGUILY_BROADCAST_ID) || (id == module->_core.id)) {
                    leguily_module_receive(&module->_core, type, payload, length, now_ms);
                }
            }
        }
    }
}
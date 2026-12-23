/**
 * @file
 * @brief  Librairie Arduino LeGuily-Module : API pour les modules d'extension (passerelle ESP32)
 *
 * Enveloppe C++ autour du code C partagé (leguily_module, leguily_frame, leguily_payload).
 * Tous les modules d'un même programme partagent le port Serial2 et un seul décodeur.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef LEGUILY_MODULE_ARDUINO_H
#define LEGUILY_MODULE_ARDUINO_H

#include <Arduino.h>

#include "leguily_frame.h"
#include "leguily_module.h"
#include "leguily_protocol.h"

/* Noms courts du README, pour que les exemples compilent tels quels */
#define CLASS_SENSOR         LEGUILY_CLASS_SENSOR
#define CLASS_LIGHT_ACTUATOR LEGUILY_CLASS_LIGHT_ACTUATOR
#define CLASS_MOVING_MASS    LEGUILY_CLASS_MOVING_MASS
#define CLASS_MOTION         LEGUILY_CLASS_MOTION

#define LEGUILY_MAX_MODULES 8  /**< Nombre maximal de modules sur une passerelle */
#define LEGUILY_UART_RX_PIN 16 /**< IO16 de l'ESP32 : réception (fil venant du STM32) */
#define LEGUILY_UART_TX_PIN 17 /**< IO17 de l'ESP32 : émission (fil allant au STM32) */

class LeGuilyModule {

  public:
    /**
     * @brief  Démarre le module : à appeler une fois dans setup().
     * @param  id           Identifiant du module (0x01 à 0xFE)
     * @param  impactClass  Classe d'impact (CLASS_SENSOR, CLASS_LIGHT_ACTUATOR...)
     * @param  name         Nom du module (16 caractères max, facultatif)
     */
    void begin(uint8_t id, leguily_impact_class_t impactClass, const char *name = "");

    /** @brief  Fait vivre le module : à appeler à chaque tour de loop(), sans delay() long. */
    void update();

    /** @brief  Envoie une mesure à la base (SENSOR_VALUE). */
    void sendValue(uint8_t channel, float value);

    /** @brief  Envoie une consigne de mouvement à la base (MOTION_CMD, classe 3 uniquement). */
    void sendMotion(float speed, float rotation);

    /**
     * @brief  Demande l'autorisation d'agir. Ne bloque jamais.
     * @return true si le module a le droit d'agir maintenant, false sinon (il faut alors s'arrêter)
     */
    bool requestAction();

    /** @brief  true si la base a donné des nouvelles depuis moins d'une seconde. */
    bool isConnected();

    /** @brief  Enregistre la fonction appelée quand la base envoie une commande (ACTUATOR_CMD). */
    void onCommand(leguily_command_fn_t callback);

  private:
    leguily_module_t _core; /**< État C de CE module (un par objet) */

    /* ----- Partagé par tous les modules (static) ----- */
    static LeGuilyModule *_modules[LEGUILY_MAX_MODULES]; /**< Modules inscrits */
    static uint8_t _moduleCount;                         /**< Nombre de modules inscrits */
    static leguily_frame_memory_t _decoder;              /**< Le décodeur unique du port */
    static bool _serialStarted;                          /**< Serial2 déjà démarré ? */

    static void sendBytes(const uint8_t *data, uint8_t length);
    static void pollSerial();
};

#endif /* LEGUILY_MODULE_ARDUINO_H */
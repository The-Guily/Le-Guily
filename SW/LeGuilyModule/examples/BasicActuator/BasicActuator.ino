/**
 * @file
 * @brief  Exemple BasicActuator
 *
 * une LED qui n'agit qu'avec l'autorisation de la base et réagit à ses commandes.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <LeGuilyModule.h>

LeGuilyModule robot;
const int LED_PIN = 2;

void onCmd(uint8_t cmd, float value) {
    Serial.print("Commande recue : ");
    Serial.print(cmd);
    Serial.print(" valeur ");
    Serial.println(value);
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    robot.begin(0x22, CLASS_LIGHT_ACTUATOR, "LED");
    robot.onCommand(onCmd);
}

void loop() {
    robot.update();

    if (robot.requestAction()) {
        digitalWrite(LED_PIN, HIGH);
    } else {
        digitalWrite(LED_PIN, LOW);
    }
}
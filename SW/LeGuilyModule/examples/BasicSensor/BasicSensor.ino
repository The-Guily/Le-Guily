/**
 * @file
 * @brief  Exemple BasicSensor
 *
 * un capteur qui envoie une mesure toutes les 500 ms.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <LeGuilyModule.h>

LeGuilyModule robot;

void setup() {
    Serial.begin(115200);
    robot.begin(0x21, CLASS_SENSOR, "Capteur");
}

void loop() {
    robot.update();

    static uint32_t lastSend = 0;
    if (millis() - lastSend >= 500) {
        lastSend = millis();
        robot.sendValue(0, analogRead(A0));
    }
}
/*
 * BasicSensor : un module capteur qui envoie une mesure toutes les 500 ms.
 */
#include <LeGuilyModule.h>

LeGuilyModule robot;

void setup() {
    Serial.begin(115200);                  // console de l'ordinateur (débogage)
    robot.begin(0x21, CLASS_SENSOR, "Capteur");
}

void loop() {
    robot.update();                        // à chaque tour : jamais de delay() long !

    static uint32_t lastSend = 0;
    if (millis() - lastSend >= 500) {      // toutes les 500 ms, sans bloquer
        lastSend = millis();
        robot.sendValue(0, analogRead(A0));
    }
}
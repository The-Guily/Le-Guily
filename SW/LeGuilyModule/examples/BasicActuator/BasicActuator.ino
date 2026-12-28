/*
 * BasicActuator : un actionneur léger (une LED) qui n'agit qu'avec l'autorisation de la base,
 * et qui réagit aux commandes envoyées par la base.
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
        digitalWrite(LED_PIN, HIGH);       // autorisé : on agit
    } else {
        digitalWrite(LED_PIN, LOW);        // pas autorisé : on s'arrête
    }
}
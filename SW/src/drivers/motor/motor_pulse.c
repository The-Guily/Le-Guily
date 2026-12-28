/**
 * @file
 * @brief  Calcul de la largeur d'impulsion des moteurs
 *
 * convertit une commande de -100 à 100 % en durée PWM.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "motor_pulse.h"

uint32_t motor_pulse_ns(float cmd, uint32_t period_ns) {

    float duty = (cmd + 100.0f) / 200.0f;

    if (duty > 1.0f) {

        duty = 1.0f;

    } else if (duty < 0.0f) {

        duty = 0.0f;
    }

    return (uint32_t)(duty * period_ns);
}

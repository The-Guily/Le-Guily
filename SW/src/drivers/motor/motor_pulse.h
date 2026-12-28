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

#ifndef MOTOR_PULSE_H
#define MOTOR_PULSE_H

#include <stdint.h>

uint32_t motor_pulse_ns(float cmd, uint32_t period_ns);






#endif
/**
 * @file
 * @brief  Driver moteurs
 *
 * commande des deux moteurs par les drivers DRV8871 en PWM.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef MOTOR_H
#define MOTOR_H

int motor_init(void);

int motor_set(float target_right, float target_left);

int motor_stop(void);

int motor_take(void);

#endif /*MOTOR_H*/

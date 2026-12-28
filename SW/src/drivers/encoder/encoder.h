/**
 * @file
 * @brief  Driver encodeurs
 * 
 * angle des deux roues, puis position et vitesse du robot.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef ENCODER_H
#define ENCODER_H

int encoder_read(float *left_deg, float *right_deg);
int encoder_init (void);

struct wheel_state {

    float wheel_pos_left, wheel_pos_right;
    float speed_left, speed_right;
    float position;
    float speed_wheel;
};

int wheel_update(struct wheel_state *s, float dt);

#endif

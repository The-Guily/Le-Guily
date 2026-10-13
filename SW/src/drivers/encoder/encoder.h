/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : encoder.h
 *  Rôle    : Encoder
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */



int encoder_read(float *left_deg, float *right_deg);
int encoder_init (void);

struct wheel_state {

    float wheel_pos_left, wheel_pos_right;   // position cumulée de chaque roue (rad), sans retour à 0 au tour suivant
    float speed_left, speed_right;           // vitesse filtrée (rad/s)
    float position;                          // position du robot (m)     = r * (pos_l + pos_r) / 2
    float speed_wheel;                       // vitesse du robot (m/s)    = r * (vel_l + vel_r) / 2
};

int wheel_update(struct wheel_state *s, float dt);
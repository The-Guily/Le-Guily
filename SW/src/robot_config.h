/**
 * @file
 * @brief  Réglages du robot, regroupés au même endroit.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef ROBOT_CONFIG_H
#define ROBOT_CONFIG_H

/* Boucle de contrôle */
#define CONTROL_PERIOD_MS 5 /* ms, soit 200 Hz */
#define MOTORS_ENABLED    0 /* 0 = moteurs coupés. Ne passer à 1 qu'après avoir vérifié le signe de la commande */

/* Sécurité */
#define MAX_FALL_ANGLE  0.5f /* rad (environ 28,6°), à régler sur le robot */
#define START_HOLD_MS   1000 /* ms, durée debout et immobile avant de démarrer */
#define START_MAX_ANGLE 0.1f /* rad (environ 5,7°), angle maximal pour démarrer. PROVISOIRE */
#define START_MAX_GYRO  0.2f /* rad/s (environ 11°/s), rotation maximale pour démarrer. PROVISOIRE */
#define CMD_TIMEOUT_MS  500  /* ms sans commande du téléphone avant de l'annuler. PAS ENCORE UTILISÉ */

/* Axes de l'IMU : 0 = X, 1 = Y, 2 = Z. PROVISOIRES, à vérifier avec le capteur */
#define IMU_AXIS_FORWARD  0 /* accéléromètre, vers l'avant */
#define IMU_AXIS_VERTICAL 2 /* accéléromètre, vers le haut */
#define IMU_AXIS_PITCH    1 /* gyroscope, axe des roues */

/* Sens de chaque axe : 1.0f, ou -1.0f s'il est à l'envers */
#define IMU_SIGN_FORWARD  1.0f
#define IMU_SIGN_VERTICAL 1.0f
#define IMU_SIGN_PITCH    1.0f

/* Équilibre : gains PROVISOIRES, à régler sur le vrai robot */
#define FILTER_ALPHA 0.98f /* sans unité : 98 % gyroscope, 2 % accéléromètre */

/* PID de vitesse : la vitesse choisit l'angle voulu */
#define SPEED_KP  0.1f /* rad par m/s */
#define SPEED_KI  0.0f
#define SPEED_KD  0.0f
#define MAX_ANGLE 0.1f /* rad (environ 5,7°), doit rester bien plus petit que MAX_FALL_ANGLE */

/* PID d'angle : l'angle choisit la commande des moteurs */
#define ANGLE_KP 100.0f /* % par rad */
#define ANGLE_KI 0.0f
#define ANGLE_KD 0.0f
#define MAX_CMD  100.0f /* %, moteurs à fond */

/* Roues */
#define WHEEL_RADIUS_M 0.0325f /* m, roue de 65 mm de diamètre */
#define VEL_ALPHA      0.2f    /* sans unité : part de la nouvelle mesure dans la vitesse filtrée */

/* Batterie : pont diviseur R24 = 100 kOhm (haut), R25 = 27 kOhm (bas) */
#define VBAT_DIV_NUM   127   /* R24 + R25 */
#define VBAT_DIV_DEN   27    /* R25 */
#define VBAT_WARN_MV   10500 /* mV, batterie faible : prévenir (3,5 V par élément) */
#define VBAT_STOP_MV   9900  /* mV, batterie vide : arrêter (3,3 V par élément) */
#define VBAT_LOW_COUNT 5U    /* mesures basses d'affilée avant d'arrêter, soit environ 2,5 s */

/* Enregistrement des essais */
#define DATALOG_SECONDS 20   /* s, durée gardée en mémoire (4 000 octets par seconde) */
#define DATALOG_MIN_MS  1000 /* ms, un essai plus court n'est pas copié en flash */

#endif /*ROBOT_CONFIG_H*/

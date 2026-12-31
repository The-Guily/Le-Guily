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

#define CONTROL_PERIOD_MS 5 /**< ms, période de la boucle de contrôle (5 ms = 200 Hz) */
#define MOTORS_ENABLED    0 /**< 0 = moteurs coupés. Ne passer à 1 qu'après avoir vérifié le signe de la commande */

#define MAX_FALL_ANGLE  0.5f /**< rad (environ 28,6°), angle de chute, à régler sur le robot */
#define START_HOLD_MS   1000 /**< ms, durée debout et immobile avant de démarrer */
#define START_MAX_ANGLE 0.1f /**< rad (environ 5,7°), angle maximal pour démarrer. PROVISOIRE */
#define START_MAX_GYRO  0.2f /**< rad/s (environ 11°/s), rotation maximale pour démarrer. PROVISOIRE */
#define CMD_TIMEOUT_MS  500  /**< ms sans commande du PC avant de l'annuler. PAS ENCORE UTILISÉ */

#define IMU_AXIS_FORWARD  0 /**< accéléromètre, vers l'avant : 0 = X, 1 = Y, 2 = Z. PROVISOIRE */
#define IMU_AXIS_VERTICAL 2 /**< accéléromètre, vers le haut : 0 = X, 1 = Y, 2 = Z. PROVISOIRE */
#define IMU_AXIS_PITCH    1 /**< gyroscope, axe des roues : 0 = X, 1 = Y, 2 = Z. PROVISOIRE */

#define IMU_SIGN_FORWARD  1.0f /**< sens de l'axe : 1.0f, ou -1.0f s'il est à l'envers */
#define IMU_SIGN_VERTICAL 1.0f /**< sens de l'axe : 1.0f, ou -1.0f s'il est à l'envers */
#define IMU_SIGN_PITCH    1.0f /**< sens de l'axe : 1.0f, ou -1.0f s'il est à l'envers */
#define IMU_MIN_ACCEL     2.0f /**< m/s², en dessous l'IMU ne répond plus (au repos : 9,81) */
#define IMU_LOST_COUNT    10U  /**< mesures vides d'affilée avant le défaut, soit 50 ms */

#define FILTER_ALPHA 0.98f /**< sans unité : 98 % gyroscope, 2 % accéléromètre. PROVISOIRE */

#define SPEED_KP  0.1f /**< rad par m/s, PID de vitesse (choisit l'angle voulu). PROVISOIRE */
#define SPEED_KI  0.0f /**< rad par m, PID de vitesse */
#define SPEED_KD  0.0f /**< rad par m/s², PID de vitesse */
#define MAX_ANGLE 0.1f /**< rad (environ 5,7°), doit rester bien plus petit que MAX_FALL_ANGLE */

#define ANGLE_KP 100.0f /**< % par rad, PID d'angle (choisit la commande des moteurs). PROVISOIRE */
#define ANGLE_KI 0.0f   /**< % par rad.s, PID d'angle */
#define ANGLE_KD 0.0f   /**< % par rad/s, PID d'angle */
#define MAX_CMD  100.0f /**< %, moteurs à fond */

#define WHEEL_RADIUS_M 0.0325f /**< m, roue de 65 mm de diamètre */
#define VEL_ALPHA      0.2f    /**< sans unité : part de la nouvelle mesure dans la vitesse filtrée */

#define VBAT_DIV_NUM       127   /**< pont diviseur : R24 + R25 (100 + 27 kOhm) */
#define VBAT_DIV_DEN       27    /**< pont diviseur : R25 (27 kOhm) */
#define VBAT_WARN_MV       10500 /**< mV, batterie faible : prévenir (3,5 V par élément) */
#define VBAT_STOP_MV       9900  /**< mV, batterie vide : arrêter (3,3 V par élément) */
#define VBAT_LOW_COUNT     5U    /**< mesures basses d'affilée avant d'arrêter, soit environ 2,5 s */
#define BATTERY_TIMEOUT_MS 2000U /**< ms, âge maximal d'une mesure de batterie */

#define DATALOG_SECONDS 20   /**< s, durée gardée en mémoire (4 000 octets par seconde) */
#define DATALOG_MIN_MS  1000 /**< ms, un essai plus court n'est pas copié en flash */

#endif

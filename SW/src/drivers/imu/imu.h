/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : imu.h
 *  Rôle    : imu
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

struct imu_data {
	float accel[3];
	float gyro[3];
};

int imu_init(void);
int imu_read(struct imu_data *d);
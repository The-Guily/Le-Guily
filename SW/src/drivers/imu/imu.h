/**
 * @file
 * @brief  Driver IMU
 * 
 * lecture de l'accéléromètre et du gyroscope sur 3 axes.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef IMU_H
#define IMU_H

struct imu_data {
	float accel[3];
	float gyro[3];
};

int imu_init(void);
int imu_read(struct imu_data *d);

#endif /* IMU_H */

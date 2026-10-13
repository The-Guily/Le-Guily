/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : imu.c
 *  Rôle    : imu
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include "imu.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

static const struct device *const imu = DEVICE_DT_GET(DT_NODELABEL(imu));

int imu_init(void)
{
	if (!device_is_ready(imu)) {
		printk("IMU: pas prete (cablage SPI / CS ?)\n");
		return -ENODEV;
	}
	printk("IMU: OK\n");
	return 0;
}

int imu_read(struct imu_data *d)
{
	struct sensor_value acc[3], gyr[3];
	int err = sensor_sample_fetch(imu);

	if (err) {
		return err;
	}
    
	sensor_channel_get(imu, SENSOR_CHAN_ACCEL_XYZ, acc);
	sensor_channel_get(imu, SENSOR_CHAN_GYRO_XYZ, gyr);

	for (int i = 0; i < 3; i++) {
		d->accel[i] = sensor_value_to_float(&acc[i]);
		d->gyro[i] = sensor_value_to_float(&gyr[i]);
	}
	return 0;
}

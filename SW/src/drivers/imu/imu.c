/**
 * @file
 * @brief  Driver IMU
 *
 * vérifie que la centrale inertielle (sur bus SPI) est prête et lit ses 6 mesures.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "driver_init.h"
#include "imu.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(imu, LOG_LEVEL_INF);

static const struct device *const imu = DEVICE_DT_GET(DT_NODELABEL(imu));

int imu_init(void) {
    if (!device_is_ready(imu)) {
        LOG_ERR("pas prete : verifier le cablage SPI et CS");
        return -ENODEV;
    }
    return 0;
}

int imu_read(struct imu_data *d) {

    if (!device_is_ready(imu)) {
        return -ENODEV;
    }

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

LEGUILY_DRIVER_DEFINE_CRITICAL(imu, imu_init, NULL);

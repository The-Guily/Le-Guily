/**
 * @file
 * @brief  Driver encodeurs
 *
 * lit l'angle des deux roues avec les décodeurs en quadrature (qdec0, qdec1).
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "driver_init.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include "encoder.h"
#include <stdbool.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(encoder, LOG_LEVEL_INF);

static const struct device *const encodeur_0 = DEVICE_DT_GET(DT_ALIAS(qdec0));

static const struct device *const encodeur_1 = DEVICE_DT_GET(DT_ALIAS(qdec1));

int encoder_read(float *left_deg, float *right_deg) {

    struct sensor_value val_encodeur_0;
    struct sensor_value val_encodeur_1;
    int rc;

    rc = sensor_sample_fetch(encodeur_0);

    if (rc != 0) {
        return rc;
    }

    rc = sensor_sample_fetch(encodeur_1);

    if (rc != 0) {
        return rc;
    }

    rc = sensor_channel_get(encodeur_0, SENSOR_CHAN_ROTATION, &val_encodeur_0);

    if (rc != 0) {
        return rc;
    }

    rc = sensor_channel_get(encodeur_1, SENSOR_CHAN_ROTATION, &val_encodeur_1);

    if (rc != 0) {
        return rc;
    }

    *left_deg = sensor_value_to_float(&val_encodeur_0);
    *right_deg = sensor_value_to_float(&val_encodeur_1);

    return 0;
}

int encoder_init(void) {

    if (!device_is_ready(encodeur_0)) {

        LOG_ERR("encodeur gauche pas pret");
        return -ENODEV;
    }
    if (!device_is_ready(encodeur_1)) {

        LOG_ERR("encodeur droit pas pret");
        return -ENODEV;
    }
    return 0;
}

LEGUILY_DRIVER_DEFINE_CRITICAL(encoder, encoder_init, NULL);

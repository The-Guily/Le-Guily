/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : encoder.c
 *  Rôle    : Encoder
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>
#include "encoder.h"
#include <stdbool.h>


#define DEG_TO_RAD (3.14159265f / 180.0f)
#define VEL_ALPHA 0.2f
#define WHEEL_RADIUS_M 0.0325f

#if DT_NODE_EXISTS(DT_ALIAS(qdec0)) && DT_NODE_EXISTS(DT_ALIAS(qdec1))

static const struct device *const encodeur_0 = DEVICE_DT_GET(DT_ALIAS(qdec0));

static const struct device *const encodeur_1 = DEVICE_DT_GET(DT_ALIAS(qdec1));

int encoder_read(float *left_deg, float *right_deg){

    struct sensor_value val_encodeur_0;
    struct sensor_value val_encodeur_1;
    int rc;

    rc = sensor_sample_fetch(encodeur_0);

	if (rc != 0) {
		printk("Failed to fetch sample (%d)\n", rc);
		return rc;
	}

    rc = sensor_sample_fetch(encodeur_1);

	if (rc != 0) {
		printk("Failed to fetch sample 1(%d)\n", rc);
		return rc;
	}

	rc = sensor_channel_get(encodeur_0, SENSOR_CHAN_ROTATION, &val_encodeur_0);

	if (rc != 0) {
		printk("Failed to get data (%d)\n", rc);
		return rc;
	}

    rc = sensor_channel_get(encodeur_1, SENSOR_CHAN_ROTATION, &val_encodeur_1);

	if (rc != 0) {
		printk("Failed to get data (%d)\n", rc);
		return rc;
	}

    *left_deg  = sensor_value_to_float(&val_encodeur_0);
    *right_deg = sensor_value_to_float(&val_encodeur_1);

    return 0;
}

static float wrap_deg (float value){

    if (value > 180.0f){

        value = value - 360.0f;
    }
    else if (value < -180.0f){

        value = value + 360.0f;
    }

    return value;
}

int wheel_update(struct wheel_state *s, float dt){

    static float last_left;
    static float last_right;

    static bool first_measure = true;

    float left;
    float right;

    int rc = encoder_read (&left, &right);

    if (rc != 0){

        return rc;
    }

    if (first_measure){

        last_left = left;
        last_right = right;
        first_measure = false;
        return 0;
    }

    float delta_left = wrap_deg(last_left - left) * DEG_TO_RAD;
    float delta_right = wrap_deg(last_right - right) * DEG_TO_RAD;

    last_right = right;
    last_left = left;

    s->wheel_pos_left = s->wheel_pos_left + delta_left;
    s->wheel_pos_right = s->wheel_pos_right + delta_right;

    s->speed_left = s->speed_left + (VEL_ALPHA * (delta_left / dt - s->speed_left));
    s->speed_right = s->speed_right + (VEL_ALPHA * (delta_right / dt - s->speed_right));

    s->position = WHEEL_RADIUS_M * (s->wheel_pos_left + s->wheel_pos_right) / 2.0f;
    s->speed_wheel = WHEEL_RADIUS_M * (s->speed_left + s->speed_right) / 2.0f;
    
    return 0;
}


int encoder_init (void){

    if (!device_is_ready(encodeur_0)) {
    
	    printk("Qdec device is not ready\n");
	    return -ENODEV;
    }
    if (!device_is_ready(encodeur_1)) {

	    printk("Qdec device 1 is not ready\n");
	    return -ENODEV;
    }
    return 0;
}

#else /* pas de qdec (QEMU) */

int encoder_init(void)
{
    return -ENOTSUP;
}

int encoder_read(float *left_deg, float *right_deg)
{
    ARG_UNUSED(left_deg);
    ARG_UNUSED(right_deg);
    return -ENOTSUP;
}

int wheel_update(struct wheel_state *s, float dt)
{
    ARG_UNUSED(s);
    ARG_UNUSED(dt);
    return -ENOTSUP;
}

#endif
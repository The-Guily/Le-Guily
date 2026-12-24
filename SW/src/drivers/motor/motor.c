/**
 * @file
 * @brief  Driver moteurs
 *
 * commande des deux moteurs par les drivers DRV8871 en PWM.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "motor.h"
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>

static const struct device *const pwm_left = DEVICE_DT_GET(DT_NODELABEL(pwm_left));
static const struct device *const pwm_right = DEVICE_DT_GET(DT_NODELABEL(pwm_right));

int motor_init(void) {

    if (!device_is_ready(pwm_left) || !device_is_ready(pwm_right)) {

        return -ENODEV;
    }

    return 0;
}

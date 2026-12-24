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

#include "driver_init.h"
#include "motor.h"
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>
#include <zephyr/dt-bindings/pwm/stm32_pwm.h>
#include "motor_pulse.h"
#include <zephyr/kernel.h>
#include <errno.h>

#define MOTOR_PERIOD_NS 50000U

static const struct device *const pwm_left = DEVICE_DT_GET(DT_NODELABEL(pwm_left));
static const struct device *const pwm_right = DEVICE_DT_GET(DT_NODELABEL(pwm_right));

// Seul thread autorisé à commander les moteurs
static k_tid_t owner;

int motor_take(void) {

    if (owner != NULL) {
        return -EBUSY; // déjà pris
    }
    owner = k_current_get();
    return 0;
}

int motor_init(void) {

    if (!device_is_ready(pwm_left) || !device_is_ready(pwm_right)) {

        return -ENODEV;
    }

    return 0;
}

static int motor_apply(const struct device *pwm, float cmd) {

    uint32_t pulse = motor_pulse_ns(cmd, MOTOR_PERIOD_NS);

    // sortie CH1
    int err = pwm_set(pwm, 1, MOTOR_PERIOD_NS, pulse, PWM_POLARITY_NORMAL);
    if (err) {
        return err;
    }

    // sortie CH1N, l'inverse de CH1
    return pwm_set(pwm, 1, MOTOR_PERIOD_NS, pulse, PWM_POLARITY_NORMAL | STM32_PWM_COMPLEMENTARY);
}

int motor_set(float target_right, float target_left) {

    if (k_current_get() != owner) {

        return -EPERM; // pas le conducteur
    }

    int err = motor_apply(pwm_left, target_left);

    if (err) {
        motor_apply(pwm_right, 0);
        return err;
    }

    err = motor_apply(pwm_right, target_right);

    if (err) {

        motor_apply(pwm_left, 0);
        return err;
    }
    return 0;
}

static int motor_off(const struct device *pwm) {

    int err = pwm_set(pwm, 1, 0, 0, PWM_POLARITY_NORMAL);
    int err_n = pwm_set(pwm, 1, 0, 0, STM32_PWM_COMPLEMENTARY);

    return err ? err : err_n;
}

int motor_stop(void) {

    int err_left = motor_off(pwm_left);

    int err_right = motor_off(pwm_right);

    return err_left ? err_left : err_right;
}

LEGUILY_DRIVER_DEFINE(motor, motor_init, NULL);

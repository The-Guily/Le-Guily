/**
 * @file
 * @brief  LED de mise sous tension
 *
 * allumée dès que le programme a démarré, éteinte quand la carte n'est plus alimentée.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "driver_init.h"
#include <errno.h>
#include <zephyr/drivers/gpio.h>

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

static int led_init(void) {

    if (!gpio_is_ready_dt(&led)) {

        return -ENODEV;
    }

    return gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE); // sortie, allumée tout de suite
}

LEGUILY_DRIVER_DEFINE(led, led_init, NULL);

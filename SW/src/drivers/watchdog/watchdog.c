/**
 * @file
 * @brief  Driver watchdog
 *
 * redémarre la carte si la boucle de contrôle se bloque plus de 100 ms.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "watchdog.h"
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>

#define WATCHDOG_TIMEOUT_MS 100U

static const struct device *const wdt = DEVICE_DT_GET(DT_ALIAS(watchdog0));
static int channel;

int watchdog_init(void) {

    if (!device_is_ready(wdt)) {
        return -ENODEV;
    }

    struct wdt_timeout_cfg cfg = {
        .window.min = 0,
        .window.max = WATCHDOG_TIMEOUT_MS,
        .callback = NULL,
        .flags = WDT_FLAG_RESET_SOC,
    };

    channel = wdt_install_timeout(wdt, &cfg);
    if (channel < 0) {
        return channel;
    }

    return wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);
}

int watchdog_feed(void) {

    return wdt_feed(wdt, channel);
}

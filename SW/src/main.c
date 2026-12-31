/**
 * @file
 * @brief  Point d'entrée du firmware.
 *
 * Initialise les drivers (batterie, encodeurs, BLE, IMU). Les threads
 * démarrent ensuite tout seuls, sans être lancés depuis main().
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/kernel.h>
#include "driver_init.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/app_version.h>
#include "boot.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/** Affiche pourquoi la carte a démarré. */
static void log_reset_cause(void) {

    uint32_t cause = 0;
    int err = hwinfo_get_reset_cause(&cause);

    if (err != 0) {
        LOG_WRN("cause du redemarrage inconnue (%d)", err);
        return;
    }
    hwinfo_clear_reset_cause();

    if (cause & RESET_WATCHDOG) {
        LOG_ERR("redemarrage par le watchdog : la boucle s'est bloquee");
    } else if (cause & RESET_SOFTWARE) {
        LOG_INF("redemarrage demande par le programme");
    } else if (cause & (RESET_BROWNOUT | RESET_POR)) {
        LOG_INF("mise sous tension, ou tension trop basse");
    } else if (cause & RESET_PIN) {
        LOG_INF("redemarrage par la broche reset");
    } else {
        LOG_INF("autre cause : 0x%08x", cause);
    }
}

/** Initialise les drivers indispensables, ou les autres. Renvoie faux si l'un d'eux échoue. */
static bool init_drivers(bool critical) {

    bool ok = true;

    STRUCT_SECTION_FOREACH(leguily_driver, drv) {

        if (drv->critical != critical) {
            continue;
        }

        int err = drv->init();

        if (err) {
            LOG_ERR("%s : erreur %d", drv->name, err);
            ok = false;
            continue;
        }
        LOG_INF("%s : OK", drv->name);

        if (drv->self_test != NULL) {
            err = drv->self_test();
            if (err) {

                LOG_ERR("%s : autotest en erreur (%d)", drv->name, err);
                ok = false;

            } else {

                LOG_INF("%s : autotest OK", drv->name);
            }
        }
    }
    return ok;
}

int main(void) {

    LOG_INF("Le-Guily v%s", APP_VERSION_STRING);

    log_reset_cause();
    boot_done(init_drivers(true));
    init_drivers(false);

    LOG_INF("main termine, les threads continuent");
    return 0;
}

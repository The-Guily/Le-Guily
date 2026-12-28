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

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main(void) {

    STRUCT_SECTION_FOREACH(leguily_driver, drv) {

        int err = drv->init();

        if (err) {
            LOG_ERR("%s : erreur %d", drv->name, err);
            continue; // passe au driver suivant
        }
        LOG_INF("%s : OK", drv->name);

        if (drv->self_test != NULL) {
            err = drv->self_test();
            if (err) {

                LOG_ERR("%s : autotest en erreur (%d)", drv->name, err);

            } else {

                LOG_INF("%s : autotest OK", drv->name);
            }
        }
    }
    LOG_INF("main termine, les threads continuent");
    return 0;
}

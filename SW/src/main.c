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

#include "include.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "driver_init.h"

int main(void) {

    STRUCT_SECTION_FOREACH(leguily_driver, drv) {

        int err = drv->init();

        if (err) {
            printk("%s : erreur %d\n", drv->name, err);
            continue; // passe au driver suivant
        }
        printk("%s : OK\n", drv->name);

        if (drv->self_test != NULL) {
            err = drv->self_test();
            printk("%s : autotest %s (%d)\n", drv->name, err ? "ERREUR" : "OK", err);
        }
    }
    printk("main terminé, les threads continuent\n");
    return 0;
}

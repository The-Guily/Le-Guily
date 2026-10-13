/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : module_manager.c
 *  Rôle    : Thread de management de priorité 2
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include "module_manager.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "priorities.h"


static void thread_module_manager(void *p1, void *p2, void *p3)
{
    while (1) {

        k_msleep(100);
    }
}


K_THREAD_DEFINE(thread_module_manager_id, STACK_SIZE, thread_module_manager, NULL, NULL, NULL,
                PRIORITY_MODULE_MANAGER, 0, 0);


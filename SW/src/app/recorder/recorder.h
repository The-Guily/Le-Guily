/**
 * @file
 * @brief  Thread RECORDER
 *
 * enregistre les essais en mémoire, les copie en flash à l'arrêt et les envoie en CSV par USB.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#ifndef RECORDER_H
#define RECORDER_H

#include "datalog.h"
#include "robot_mode.h"

void recorder_add(const struct datalog_entry *entry);

void recorder_save(robot_mode_t stop_mode);

/** Vrai tant que la copie n'est pas finie : le robot ne doit pas repartir. */
bool recorder_is_busy(void);

#endif

#ifndef RECORDER_H
#define RECORDER_H

#include "datalog.h"
#include "robot_mode.h"

void recorder_add(const struct datalog_entry *entry);

void recorder_save(robot_mode_t stop_mode);

/** Vrai tant que la copie n'est pas finie : le robot ne doit pas repartir. */
bool recorder_is_busy(void);

#endif /* RECORDER_H */

#ifndef RECORDER_H
#define RECORDER_H

#include "datalog.h"

void recorder_add(const struct datalog_entry *entry);

/** Demande la copie en flash. Rend la main tout de suite. */
void recorder_save(void);

/** Vrai tant que la copie n'est pas finie : le robot ne doit pas repartir. */
bool recorder_is_busy(void);

#endif /* RECORDER_H */

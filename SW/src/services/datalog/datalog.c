/**
 * @file
 * @brief  Service DATALOG
 *
 * tampon circulaire qui garde les dernières mesures.
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include "datalog.h"

void datalog_init(datalog_t *log, struct datalog_entry *entries, uint32_t capacity) {

    log->entries = entries;
    log->capacity = capacity;
    log->next = 0;
    log->count = 0;
}

void datalog_add(datalog_t *log, const struct datalog_entry *entry) {

    log->entries[log->next] = *entry;

    log->next = (log->next + 1) % log->capacity;

    if (log->count < log->capacity) {
        log->count++;
    }
}

bool datalog_get(const datalog_t *log, uint32_t index, struct datalog_entry *entry) {

    if (index >= log->count) {
        return false;
    }

    uint32_t oldest = (log->next + log->capacity - log->count) % log->capacity;

    *entry = log->entries[(oldest + index) % log->capacity];
    return true;
}

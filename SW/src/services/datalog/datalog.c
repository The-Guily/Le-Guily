#include "datalog.h"

void datalog_init(datalog_t *log, struct datalog_entry *entries, uint32_t capacity) {

    log->entries = entries;
    log->capacity = capacity;
    log->next = 0;
    log->count = 0;
}

void datalog_add(datalog_t *log, const struct datalog_entry *entry) {

    log->entries[log->next] = *entry; // écrit dans la case libre

    log->next = (log->next + 1) % log->capacity; // avance, et revient à 0 après la dernière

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

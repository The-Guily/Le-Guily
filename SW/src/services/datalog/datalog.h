#ifndef DATALOG_H
#define DATALOG_H

#include <stdbool.h>
#include <stdint.h>

/** Une ligne de l'enregistrement (20 octets). */
struct datalog_entry {
    uint32_t time_ms;   // temps depuis le démarrage
    float angle;        // rad
    float target_angle; // rad
    float speed;        // m/s
    float cmd;          // %
};

/** Tampon circulaire : garde les dernières lignes. */
typedef struct datalog {
    struct datalog_entry *entries; // tableau fourni par l'appelant
    uint32_t capacity;             // nombre de cases
    uint32_t next;                 // prochaine case à écrire
    uint32_t count;                // cases remplies
} datalog_t;

_Static_assert(sizeof(struct datalog_entry) == 20, "une ligne doit faire 20 octets");

/** Prépare un enregistrement vide. */
void datalog_init(datalog_t *log, struct datalog_entry *entries, uint32_t capacity);

/** Ajoute une ligne, en écrasant la plus ancienne si c'est plein. */
void datalog_add(datalog_t *log, const struct datalog_entry *entry);

/** Lit une ligne : 0 = la plus ancienne. Faux si elle n'existe pas. */
bool datalog_get(const datalog_t *log, uint32_t index, struct datalog_entry *entry);

#endif /* DATALOG_H */
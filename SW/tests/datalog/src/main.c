#include <zephyr/ztest.h>
#include "datalog.h"

#define CAPACITY 3

ZTEST_SUITE(datalog_tests, NULL, NULL, NULL, NULL, NULL);

static void add_time(datalog_t *log, uint32_t time_ms) {
    struct datalog_entry entry = {.time_ms = time_ms};
    datalog_add(log, &entry);
}

// vide : rien à lire
ZTEST(datalog_tests, test_vide) {
    struct datalog_entry entries[CAPACITY];
    struct datalog_entry entry;
    datalog_t log;
    datalog_init(&log, entries, CAPACITY);

    zassert_false(datalog_get(&log, 0, &entry));
}

// 10, 20 : pas encore plein
ZTEST(datalog_tests, test_pas_plein) {
    struct datalog_entry entries[CAPACITY];
    struct datalog_entry entry;
    datalog_t log;
    datalog_init(&log, entries, CAPACITY);

    add_time(&log, 10);
    add_time(&log, 20);

    zassert_true(datalog_get(&log, 0, &entry));
    zassert_equal(entry.time_ms, 10); // la plus ancienne
    zassert_true(datalog_get(&log, 1, &entry));
    zassert_equal(entry.time_ms, 20);
    zassert_false(datalog_get(&log, 2, &entry));
}

// 10, 20, 30, 40 : 10 est écrasé, et on n'écrit jamais après la fin
ZTEST(datalog_tests, test_plein) {
    struct datalog_entry entries[CAPACITY + 1]; // une case de plus, qui ne doit jamais changer
    struct datalog_entry entry;
    datalog_t log;
    datalog_init(&log, entries, CAPACITY);
    entries[CAPACITY].time_ms = 999;

    add_time(&log, 10);
    add_time(&log, 20);
    add_time(&log, 30);
    add_time(&log, 40);

    zassert_true(datalog_get(&log, 0, &entry));
    zassert_equal(entry.time_ms, 20); // la plus ancienne
    zassert_true(datalog_get(&log, 2, &entry));
    zassert_equal(entry.time_ms, 40); // la plus récente
    zassert_false(datalog_get(&log, 3, &entry));
    zassert_equal(entries[CAPACITY].time_ms, 999);
}

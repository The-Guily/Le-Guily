/**
 * @file
 * @brief  Tests du tampon circulaire
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include "datalog.h"

#define CAPACITY 3

ZTEST_SUITE(datalog_tests, NULL, NULL, NULL, NULL, NULL);

static void add_time(datalog_t *log, uint32_t time_ms) {
    struct datalog_entry entry = {.time_ms = time_ms};
    datalog_add(log, &entry);
}

ZTEST(datalog_tests, test_vide) {
    struct datalog_entry entries[CAPACITY];
    struct datalog_entry entry;
    datalog_t log;
    datalog_init(&log, entries, CAPACITY);

    zassert_false(datalog_get(&log, 0, &entry));
}

ZTEST(datalog_tests, test_pas_plein) {
    struct datalog_entry entries[CAPACITY];
    struct datalog_entry entry;
    datalog_t log;
    datalog_init(&log, entries, CAPACITY);

    add_time(&log, 10);
    add_time(&log, 20);

    zassert_true(datalog_get(&log, 0, &entry));
    zassert_equal(entry.time_ms, 10);
    zassert_true(datalog_get(&log, 1, &entry));
    zassert_equal(entry.time_ms, 20);
    zassert_false(datalog_get(&log, 2, &entry));
}

ZTEST(datalog_tests, test_plein) {
    struct datalog_entry entries[CAPACITY + 1];
    struct datalog_entry entry;
    datalog_t log;
    datalog_init(&log, entries, CAPACITY);
    entries[CAPACITY].time_ms = 999;

    add_time(&log, 10);
    add_time(&log, 20);
    add_time(&log, 30);
    add_time(&log, 40);

    zassert_true(datalog_get(&log, 0, &entry));
    zassert_equal(entry.time_ms, 20);
    zassert_true(datalog_get(&log, 2, &entry));
    zassert_equal(entry.time_ms, 40);
    zassert_false(datalog_get(&log, 3, &entry));
    zassert_equal(entries[CAPACITY].time_ms, 999);
}

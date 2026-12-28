/**
 * @file
 * @brief  Tests des règles de sécurité
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include <math.h>
#include "safety_check.h"

ZTEST_SUITE(safety_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(safety_tests, test_debout) {
    zassert_false(safety_is_fallen(0.0f));
    zassert_false(safety_is_fallen(0.3f));
    zassert_false(safety_is_fallen(-0.3f));
}

ZTEST(safety_tests, test_tombe) {
    zassert_true(safety_is_fallen(0.7f));
    zassert_true(safety_is_fallen(-0.7f));
}

ZTEST(safety_tests, test_angle_invalide) {
    zassert_true(safety_is_fallen(NAN));
}
ZTEST(safety_tests, test_maintien) {
    uint32_t hold_ms = 0;

    for (int i = 0; i < 199; i++) {
        zassert_false(safety_can_start(&hold_ms, 0.0f, 0.0f));
    }
    zassert_true(safety_can_start(&hold_ms, 0.0f, 0.0f));
}

ZTEST(safety_tests, test_maintien_interrompu) {
    uint32_t hold_ms = 900;

    zassert_false(safety_can_start(&hold_ms, 0.0f, 0.5f));
    zassert_equal(hold_ms, 0);
}

ZTEST(safety_tests, test_maintien_refuse) {
    uint32_t hold_ms = 1000;

    zassert_false(safety_can_start(&hold_ms, 0.3f, 0.0f));
    hold_ms = 1000;
    zassert_false(safety_can_start(&hold_ms, NAN, 0.0f));
}

ZTEST(safety_tests, test_batterie_vide) {
    uint32_t low_count = 0;

    for (int i = 0; i < 4; i++) {
        zassert_false(safety_battery_low(&low_count, 9800));
    }
    zassert_true(safety_battery_low(&low_count, 9800));
}

ZTEST(safety_tests, test_batterie_creux) {
    uint32_t low_count = 4;

    zassert_false(safety_battery_low(&low_count, 11000));
    zassert_equal(low_count, 0);
    zassert_false(safety_battery_low(&low_count, 9800));
}

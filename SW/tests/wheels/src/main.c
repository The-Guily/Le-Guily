/**
 * @file
 * @brief  Tests du service WHEELS
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include "wheels.h"

#define DT 0.005f

ZTEST_SUITE(wheels_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(wheels_tests, test_premiere_mesure) {
    struct wheel_state ws = {0};

    wheel_update(&ws, 90.0f, 200.0f, DT);
    zassert_within(ws.position, 0.0f, 0.0001f);
}

ZTEST(wheels_tests, test_avance) {
    struct wheel_state ws = {0};

    wheel_update(&ws, 90.0f, 90.0f, DT);
    wheel_update(&ws, 80.0f, 80.0f, DT);
    zassert_within(ws.wheel_pos_left, 0.1745f, 0.0001f);
    zassert_within(ws.position, 0.00567f, 0.0001f);
}

ZTEST(wheels_tests, test_passage_zero) {
    struct wheel_state ws = {0};

    wheel_update(&ws, 5.0f, 5.0f, DT);
    wheel_update(&ws, 355.0f, 355.0f, DT);
    zassert_within(ws.wheel_pos_left, 0.1745f, 0.0001f);
}

ZTEST(wheels_tests, test_sur_place) {
    struct wheel_state ws = {0};

    wheel_update(&ws, 90.0f, 90.0f, DT);
    wheel_update(&ws, 80.0f, 100.0f, DT);
    zassert_within(ws.position, 0.0f, 0.0001f);
}

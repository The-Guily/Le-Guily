/**
 * @file
 * @brief  Tests du filtre complémentaire
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include "angle.h"

ZTEST_SUITE(angle_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(angle_tests, test_melange) {
    angle_filter_t filter;
    angle_init(&filter, 0.98f, 10.0f);

    float angle = angle_update(&filter, 12.0f, 20.0f, 0.005f);
    zassert_within(angle, 10.138f, 0.001f);

    angle = angle_update(&filter, 12.0f, 20.0f, 0.005f);
    zassert_within(angle, 10.273f, 0.001f);
}

ZTEST(angle_tests, test_immobile) {
    angle_filter_t filter;
    angle_init(&filter, 0.98f, 0);

    for (int i = 0; i < 1000; i++) {

        (void)angle_update(&filter, 0, 0, 0.005f);
    }
    zassert_within(filter.angle, 0, 0.001f);
}

ZTEST(angle_tests, test_recalage) {
    angle_filter_t filter;
    angle_init(&filter, 0.98f, 10);

    for (int i = 0; i < 1000; i++) {

        (void)angle_update(&filter, 0, 0, 0.005f);
    }
    zassert_within(filter.angle, 0, 0.001f);
}

#include <math.h>

#define GRAVITY 9.81f
#define DEG_30  0.5236f
#define DEG_90  1.5708f

ZTEST(angle_tests, test_accel) {

    zassert_within(angle_from_accel(0.0f, GRAVITY), 0.0f, 0.001f);

    zassert_within(angle_from_accel(GRAVITY * sinf(DEG_30), GRAVITY * cosf(DEG_30)), DEG_30, 0.001f);
    zassert_within(angle_from_accel(GRAVITY * sinf(-DEG_30), GRAVITY * cosf(-DEG_30)), -DEG_30, 0.001f);

    zassert_within(angle_from_accel(GRAVITY * sinf(DEG_90), GRAVITY * cosf(DEG_90)), DEG_90, 0.001f);
}

/**
 * @file
 * @brief  Tests du service BALANCE
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include <math.h>
#include "balance.h"

#define GRAVITY 9.81f
#define DT      0.005f

ZTEST_SUITE(balance_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(balance_tests, test_droit) {
    balance_t balance;
    balance_init(&balance, 0.0f);

    float cmd = balance_update(&balance, 0.0f, 0.0f, 0.0f, GRAVITY, 0.0f, DT);
    zassert_within(cmd, 0.0f, 0.01f);
}

ZTEST(balance_tests, test_penche) {
    balance_t balance;
    balance_init(&balance, 0.1f);

    float cmd = balance_update(&balance, 0.0f, 0.0f, GRAVITY * sinf(0.1f), GRAVITY * cosf(0.1f), 0.0f, DT);
    zassert_within(cmd, -10.0f, 0.01f);
}

ZTEST(balance_tests, test_vitesse) {
    balance_t balance;
    balance_init(&balance, 0.0f);

    float cmd = balance_update(&balance, 0.0f, 0.2f, 0.0f, GRAVITY, 0.0f, DT);
    zassert_within(cmd, -2.0f, 0.01f);
}

ZTEST(balance_tests, test_gyro) {
    balance_t balance;
    balance_init(&balance, 0.0f);

    float cmd = balance_update(&balance, 0.0f, 0.0f, 0.0f, GRAVITY, 1.0f, DT);
    zassert_within(cmd, -0.49f, 0.01f);
}

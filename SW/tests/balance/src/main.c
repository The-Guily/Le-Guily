#include <zephyr/ztest.h>
#include <math.h>
#include "balance.h"

#define GRAVITY 9.81f
#define DT      0.005f

ZTEST_SUITE(balance_tests, NULL, NULL, NULL, NULL, NULL);

// droit et immobile : rien à corriger
ZTEST(balance_tests, test_droit) {
    balance_t balance;
    balance_init(&balance, 0.0f);

    float cmd = balance_update(&balance, 0.0f, 0.0f, 0.0f, GRAVITY, 0.0f, DT);
    zassert_within(cmd, 0.0f, 0.01f);
}

// penché de 0,1 rad : 100 * (0 - 0,1) = -10
ZTEST(balance_tests, test_penche) {
    balance_t balance;
    balance_init(&balance, 0.1f);

    float cmd = balance_update(&balance, 0.0f, 0.0f, GRAVITY * sinf(0.1f), GRAVITY * cosf(0.1f), 0.0f, DT);
    zassert_within(cmd, -10.0f, 0.01f);
}

// droit mais avance à 0,2 m/s : angle voulu -0,02, puis 100 * -0,02 = -2
ZTEST(balance_tests, test_vitesse) {
    balance_t balance;
    balance_init(&balance, 0.0f);

    float cmd = balance_update(&balance, 0.0f, 0.2f, 0.0f, GRAVITY, 0.0f, DT);
    zassert_within(cmd, -2.0f, 0.01f);
}

// commence à tomber à 1 rad/s : angle = 0,98 * 0,005 = 0,0049, puis 100 * -0,0049 = -0,49
ZTEST(balance_tests, test_gyro) {
    balance_t balance;
    balance_init(&balance, 0.0f);

    float cmd = balance_update(&balance, 0.0f, 0.0f, 0.0f, GRAVITY, 1.0f, DT);
    zassert_within(cmd, -0.49f, 0.01f);
}

#include <zephyr/ztest.h>
#include "robot_mode.h"

ZTEST_SUITE(robot_mode_tests, NULL, NULL, NULL, NULL, NULL);

// tenu droit : il démarre
ZTEST(robot_mode_tests, test_demarrage) {
    struct robot_events ev = {.can_start = true};
    zassert_equal(robot_mode_next(ROBOT_IDLE, &ev), ROBOT_BALANCE);
}

// il tombe
ZTEST(robot_mode_tests, test_chute) {
    struct robot_events ev = {.fallen = true};
    zassert_equal(robot_mode_next(ROBOT_BALANCE, &ev), ROBOT_FALLEN);
}

// redressé après une chute : il repart
ZTEST(robot_mode_tests, test_redresse) {
    struct robot_events ev = {.can_start = true};
    zassert_equal(robot_mode_next(ROBOT_FALLEN, &ev), ROBOT_BALANCE);
}

// couché : il ne démarre pas
ZTEST(robot_mode_tests, test_couche) {
    struct robot_events ev = {.can_start = true, .fallen = true};
    zassert_equal(robot_mode_next(ROBOT_IDLE, &ev), ROBOT_IDLE);
}

// panne et chute en même temps : le plus grave gagne
ZTEST(robot_mode_tests, test_panne_prioritaire) {
    struct robot_events ev = {.fault = true, .fallen = true};
    zassert_equal(robot_mode_next(ROBOT_BALANCE, &ev), ROBOT_FAULT);
}

// défaut et batterie faible : on n'en sort pas
ZTEST(robot_mode_tests, test_arret_definitif) {
    struct robot_events ev = {.can_start = true};
    zassert_equal(robot_mode_next(ROBOT_FAULT, &ev), ROBOT_FAULT);
    zassert_equal(robot_mode_next(ROBOT_LOW_BATTERY, &ev), ROBOT_LOW_BATTERY);
}

/**
 * @file
 * @brief  Tests de la machine à états du robot
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include "robot_mode.h"

ZTEST_SUITE(robot_mode_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(robot_mode_tests, test_demarrage) {
    struct robot_events ev = {.can_start = true};
    zassert_equal(robot_mode_next(ROBOT_IDLE, &ev), ROBOT_BALANCE);
}

ZTEST(robot_mode_tests, test_chute) {
    struct robot_events ev = {.fallen = true};
    zassert_equal(robot_mode_next(ROBOT_BALANCE, &ev), ROBOT_FALLEN);
}

ZTEST(robot_mode_tests, test_redresse) {
    struct robot_events ev = {.can_start = true};
    zassert_equal(robot_mode_next(ROBOT_FALLEN, &ev), ROBOT_BALANCE);
}

ZTEST(robot_mode_tests, test_couche) {
    struct robot_events ev = {.can_start = true, .fallen = true};
    zassert_equal(robot_mode_next(ROBOT_IDLE, &ev), ROBOT_IDLE);
}

ZTEST(robot_mode_tests, test_panne_prioritaire) {
    struct robot_events ev = {.fault = true, .fallen = true};
    zassert_equal(robot_mode_next(ROBOT_BALANCE, &ev), ROBOT_FAULT);
}

ZTEST(robot_mode_tests, test_arret_definitif) {
    struct robot_events ev = {.can_start = true};
    zassert_equal(robot_mode_next(ROBOT_FAULT, &ev), ROBOT_FAULT);
    zassert_equal(robot_mode_next(ROBOT_LOW_BATTERY, &ev), ROBOT_LOW_BATTERY);
}

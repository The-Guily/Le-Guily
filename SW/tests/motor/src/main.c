/**
 * @file
 * @brief  Tests du calcul de la largeur d'impulsion des moteurs
 *
 * @author Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
 */

#include <zephyr/ztest.h>
#include "motor_pulse.h"

ZTEST_SUITE(motor_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(motor_tests, test_valeurs) {
    zassert_equal(motor_pulse_ns(-100.0f, 50000), 0);
    zassert_equal(motor_pulse_ns(0.0f, 50000), 25000);
    zassert_equal(motor_pulse_ns(50.0f, 50000), 37500);
    zassert_equal(motor_pulse_ns(100.0f, 50000), 50000);
}

ZTEST(motor_tests, test_limite) {
    zassert_equal(motor_pulse_ns(-120.0f, 50000), 0);
    zassert_equal(motor_pulse_ns(120.0f, 50000), 50000);
}

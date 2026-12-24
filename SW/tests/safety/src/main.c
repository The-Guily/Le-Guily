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

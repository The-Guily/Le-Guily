#include <zephyr/ztest.h>
#include "pid.h"

ZTEST_SUITE(pid_tests, NULL, NULL, NULL, NULL, NULL);

ZTEST(pid_tests, test_p_seul) {
    pid_controller_t pid;
    pid_init(&pid, 4.0f, 0.0f, 0.0f, 100.0f);

    zassert_within(pid_update(&pid, 0.0f, 5.0f, 0.005f), -20.0f, 0.001f);
}

ZTEST(pid_tests, test_i_seul) {
    pid_controller_t pid;
    pid_init(&pid, 0.0f, 10.0f, 0.0f, 100.0f);

    float cmd = pid_update(&pid, 0.0f, -5.0f, 0.005f);
    zassert_within(cmd, 0.25f, 0.001f);

    cmd = pid_update(&pid, 0.0f, -5.0f, 0.005f);
    zassert_within(cmd, 0.5f, 0.001f);
}

ZTEST(pid_tests, test_d_seul) {
    pid_controller_t pid;
    pid_init(&pid, 0.0f, 0.0f, 0.1f, 100.0f);

    (void)pid_update(&pid, 0.0f, -4.0f, 0.005f);

    float cmd = pid_update(&pid, 0.0f, -5.0f, 0.005f);
    zassert_within(cmd, 20.0f, 0.001f);
}

ZTEST(pid_tests, test_limite) {
    pid_controller_t pid;
    pid_init(&pid, 4.0f, 0.0f, 0.0f, 100.0f);

    zassert_within(pid_update(&pid, 0.0f, 40.0f, 0.005f), -100.0f, 0.001f);
    zassert_within(pid_update(&pid, 0.0f, -40.0f, 0.005f), 100.0f, 0.001f);
}

ZTEST(pid_tests, test_emballement) {
    pid_controller_t pid;
    pid_init(&pid, 0.0f, 10.0f, 0.0f, 100.0f);

    for (int i = 0; i < 2000; i++) {
        (void)pid_update(&pid, 0.0f, -20.0f, 0.005f);
    }

    zassert_within(pid.integral, 100, 0.001f);
}

ZTEST(pid_tests, test_premier_appel) {
    pid_controller_t pid;
    pid_init(&pid, 0.0f, 0.0f, 0.1f, 100.0f);

    float cmd = pid_update(&pid, 0.0f, -4.0f, 0.005f);
    zassert_within(cmd, 0.0f, 0.001f);
}

ZTEST(pid_tests, test_balance) {
    balance_pid_t balance;
    pid_init(&balance.speed, 0.1f, 0.0f, 0.0f, 0.1f);
    pid_init(&balance.angle, 100.0f, 0.0f, 0.0f, 100.0f);

    // droit, mais avance à 0,2 m/s
    float cmd = balance_pid_update(&balance, 0.0f, 0.2f, 0.0f, 0.005f);
    zassert_within(cmd, -2.0f, 0.001f);

    // penche déjà comme demandé : rien à corriger
    cmd = balance_pid_update(&balance, 0.0f, 0.2f, -0.02f, 0.005f);
    zassert_within(cmd, 0.0f, 0.001f);
}

ZTEST(pid_tests, test_balance_limite) {
    balance_pid_t balance;
    pid_init(&balance.speed, 0.1f, 0.0f, 0.0f, 0.1f);
    pid_init(&balance.angle, 100.0f, 0.0f, 0.0f, 100.0f);

    // 5 m/s : l'angle voulu (-0,5 rad) est limité à -0,1 rad
    float cmd = balance_pid_update(&balance, 0.0f, 5.0f, 0.0f, 0.005f);
    zassert_within(cmd, -10.0f, 0.001f);
}

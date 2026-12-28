#include "motor_pulse.h"

uint32_t motor_pulse_ns(float cmd, uint32_t period_ns) {

    float duty = (cmd + 100.0f) / 200.0f;

    if (duty > 1.0f) {

        duty = 1.0f;

    } else if (duty < 0.0f) {

        duty = 0.0f;
    }

    return (uint32_t)(duty * period_ns);
}

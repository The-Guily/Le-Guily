cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_motor)

target_sources(app PRIVATE
    src/main.c
    ../../src/drivers/motor/motor_pulse.c
)

target_include_directories(app PRIVATE ../../src/drivers/motor)
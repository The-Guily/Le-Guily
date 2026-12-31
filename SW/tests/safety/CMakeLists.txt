cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_safety)

target_sources(app PRIVATE
    src/main.c
    ../../src/services/safety_check/safety_check.c
)

target_include_directories(app PRIVATE

    ../../src/services/safety_check
    ../../src

)
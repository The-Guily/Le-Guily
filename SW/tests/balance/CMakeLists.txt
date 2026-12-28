cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_balance)

target_sources(app PRIVATE
    src/main.c
    ../../src/algorithms/angle/angle.c
    ../../src/algorithms/pid/pid.c
    ../../src/services/balance/balance.c
)

target_include_directories(app PRIVATE

    ../../src/algorithms/angle
    ../../src/algorithms/pid
    ../../src/services/balance
    ../../src

)
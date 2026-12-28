cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_robot_mode)

target_sources(app PRIVATE
    src/main.c
    ../../src/services/robot_mode/robot_mode.c
)

target_include_directories(app PRIVATE ../../src/services/robot_mode)
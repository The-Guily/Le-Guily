cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(test_datalog)

target_sources(app PRIVATE
    src/main.c
    ../../src/services/datalog/datalog.c
)

target_include_directories(app PRIVATE ../../src/services/datalog)
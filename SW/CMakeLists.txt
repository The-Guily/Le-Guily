cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(my_zephyr_Le_Guily)

zephyr_linker_sources(SECTIONS sections-rom.ld)

target_sources(app PRIVATE

    src/main.c
    src/app/telemetry/telemetry.c
    src/app/module_manager/module_manager.c
    src/app/control/control.c
    src/app/safety/safety.c
    src/drivers/battery/battery.c
    src/drivers/encoder/encoder.c
    src/drivers/ble/ble.c
    src/drivers/imu/imu.c
    src/drivers/ext_uart/ext_uart.c
    LeGuilyModule/src/leguily_frame.c
    src/drivers/motor/motor.c
    src/drivers/motor/motor_pulse.c
    src/algorithms/angle/angle.c
    src/algorithms/pid/pid.c
    src/services/balance/balance.c
    src/services/safety_check/safety_check.c
    src/drivers/watchdog/watchdog.c

)

target_include_directories(app PRIVATE

    src/app/telemetry
    src/app/control
    src/app/safety
    src/app/module_manager
    src/app
    src
    src/drivers/battery
    src/drivers/encoder
    src/drivers/ble
    src/drivers/imu
    src/drivers/ext_uart
    src/drivers/watchdog
    LeGuilyModule/src
    src/drivers/motor
    src/algorithms/angle
    src/algorithms/pid
    src/services/balance
    src/services/safety_check

)
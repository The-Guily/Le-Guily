target_sources(app PRIVATE
    battery/battery.c
    ble/ble.c
    encoder/encoder.c
    ext_uart/ext_uart.c
    imu/imu.c
    motor/motor.c
    motor/motor_pulse.c
    watchdog/watchdog.c
    led/led.c
)

target_include_directories(app PRIVATE
    battery
    ble
    encoder
    ext_uart
    imu
    motor
    watchdog
)
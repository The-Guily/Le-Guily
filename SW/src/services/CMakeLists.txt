target_sources(app PRIVATE
    balance/balance.c
    safety_check/safety_check.c
    robot_mode/robot_mode.c
    datalog/datalog.c
    wheels/wheels.c
)

target_include_directories(app PRIVATE
    balance
    safety_check
    robot_mode
    datalog
    wheels
)
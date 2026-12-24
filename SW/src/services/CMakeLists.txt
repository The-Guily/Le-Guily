target_sources(app PRIVATE
    balance/balance.c
    safety_check/safety_check.c
)

target_include_directories(app PRIVATE
    balance
    safety_check
)
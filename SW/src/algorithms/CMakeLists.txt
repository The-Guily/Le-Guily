target_sources(app PRIVATE
    angle/angle.c
    pid/pid.c
)

target_include_directories(app PRIVATE
    angle
    pid
)
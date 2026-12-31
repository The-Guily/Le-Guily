target_sources(app PRIVATE
    control/control.c
    module_manager/module_manager.c
    safety/safety.c
    telemetry/telemetry.c
    channels/channels.c
    recorder/recorder.c
    boot/boot.c
)

target_include_directories(app PRIVATE
    .
    control
    module_manager
    safety
    telemetry
    channels
    recorder
    boot
)
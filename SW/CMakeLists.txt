cmake_minimum_required(VERSION 3.28.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(my_zephyr_Le_Guily)

# Table des drivers (LEGUILY_DRIVER_DEFINE)
zephyr_linker_sources(SECTIONS sections-rom.ld)

target_sources(app PRIVATE
    src/main.c
    LeGuilyModule/src/leguily_frame.c
)

target_include_directories(app PRIVATE
    src
    LeGuilyModule/src
)

target_compile_options(app PRIVATE
    -Wextra
    -Wshadow
    -Wno-unused-parameter
)

add_subdirectory(src/drivers)
add_subdirectory(src/algorithms)
add_subdirectory(src/services)
add_subdirectory(src/app)
add_subdirectory(src/user)
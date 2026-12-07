cmake_minimum_required(VERSION 3.20)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(aquasos)

target_sources(app PRIVATE
    src/main.c
    src/buzzer.c
    src/servo.c
    src/sensors.c
    src/led.c
    src/comms.c
)


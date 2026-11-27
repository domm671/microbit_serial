cmake_minimum_required(VERSION 3.28.1)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(microbit_serial)

target_sources(app PRIVATE
  src/main.c
  src/serial_protocol.c
  src/board_actions.c
)

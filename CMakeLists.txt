cmake_minimum_required(VERSION 3.20)
project(avionics_bus_bit
    VERSION 0.1.0
    LANGUAGES C
    DESCRIPTION "MIL-STD-1553 + CAN 2.0A/B avionics bus library with Built-In-Test fault injection"
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/apps)

enable_testing()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(FetchDeps)

# Core library --------------------------------------------------------------
add_library(abus STATIC
    src/util/parity.c
    src/util/crc.c
    src/util/bitops.c
    src/1553/command.c
    src/1553/status.c
    src/1553/data.c
    src/1553/bus.c
    src/1553/rt.c
    src/1553/monitor.c
    src/can/frame.c
    src/can/crc.c
    src/can/transceiver.c
    src/bit/injector.c
    src/bit/scenarios.c
)
target_include_directories(abus PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(abus PRIVATE abus_warnings)

# Apps ----------------------------------------------------------------------
add_executable(abus_cli src/apps/abus_cli.c)
target_link_libraries(abus_cli PRIVATE abus abus_warnings)

add_executable(abus_demo src/apps/abus_demo.c)
target_link_libraries(abus_demo PRIVATE abus abus_warnings)

# Tests ---------------------------------------------------------------------
add_subdirectory(tests)

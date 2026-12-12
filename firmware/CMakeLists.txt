cmake_minimum_required(VERSION 3.13...3.27)

# a2pico library: a local copy (A2PICO_SRC), or the pinned commit below (see "Pinned upstreams" in
# README.md for how to move it)
set(A2PICO_SRC "" CACHE PATH "a2pico library source (optional)")
set(A2PICO_COMMIT d7e54168ad379bc26123a6167f0ecb5b78cdf4f2)   # oliverschmidt/a2pico main, 10 Dec 2026
include(FetchContent)
if (A2PICO_SRC)
    FetchContent_Declare(a2pico SOURCE_DIR ${A2PICO_SRC})
else ()
    FetchContent_Declare(a2pico GIT_REPOSITORY https://github.com/oliverschmidt/a2pico.git GIT_TAG ${A2PICO_COMMIT})
endif ()
FetchContent_MakeAvailable(a2pico)

if (NOT DEFINED PICO_BOARD)
    set(PICO_BOARD "a2pico2" CACHE STRING "Target board" FORCE)
endif ()
include(pico_sdk_import.cmake)
project(a2pico-dataport C CXX ASM)
pico_sdk_init()

add_executable(a2pico-dataport main.c board.c clipdec.c)
target_include_directories(a2pico-dataport PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
pico_enable_stdio_uart(a2pico-dataport 0)
pico_enable_stdio_usb(a2pico-dataport 1)
target_link_libraries(a2pico-dataport PRIVATE a2pico pico_multicore pico_stdlib)
pico_add_extra_outputs(a2pico-dataport)

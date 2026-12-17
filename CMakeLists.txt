cmake_minimum_required(VERSION 3.28)

project(Hermes
        VERSION 0.1.0
        DESCRIPTION "Unified package management frontend"
        LANGUAGES C
)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(hermes
        src/cli/main.c
)

target_compile_definitions(hermes PRIVATE
        _POSIX_C_SOURCE=200809L
)

target_compile_options(hermes PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

include(CTest)
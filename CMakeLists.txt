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

add_library(hermes_core STATIC
        src/core/command.c
        src/core/process.c
        src/backend/apt.c
)

target_include_directories(hermes_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(hermes_core PRIVATE
        _POSIX_C_SOURCE=200809L
)

add_executable(hermes src/cli/main.c)
target_link_libraries(hermes PRIVATE hermes_core)

include(CTest)

if(BUILD_TESTING)
    add_executable(hermes_command_test
            test/command_test.c
    )
    target_link_libraries(hermes_command_test PRIVATE hermes_core)
    add_test(NAME CommandTest COMMAND hermes_command_test)

    add_executable(hermes_apt_backend_test
            test/apt_backend_test.c
    )
    target_link_libraries(hermes_apt_backend_test PRIVATE hermes_core)
    add_test(NAME AptBackendTest COMMAND hermes_apt_backend_test)
endif()
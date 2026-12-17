cmake_minimum_required(VERSION 3.28)

project(Hermes
        VERSION 0.1.0
        DESCRIPTION "Unified package management frontend"
        LANGUAGES C
)

# ========================================
# Platform
# ========================================

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Hermes currently supports Linux only.")
endif()

# ========================================
# Language configuration
# ========================================

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)
include(CTest)

# ========================================
# Compiler warnings
# ========================================

function(hermes_enable_warnings target)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wshadow
                -Wstrict-prototypes
                -Wmissing-prototypes
        )
    endif()
endfunction()

# ========================================
# Hermes Core
# ========================================

add_library(hermes_core STATIC
        include/hermes/backend.h
        include/hermes/command.h
        include/hermes/error.h
        include/hermes/process.h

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

hermes_enable_warnings(hermes_core)

# ========================================
# Hermes CLI
# ========================================

add_executable(hermes
        src/cli/main.c
)

target_link_libraries(hermes PRIVATE
        hermes_core
)

target_compile_definitions(hermes PRIVATE
        HERMES_VERSION="${PROJECT_VERSION}"
)

hermes_enable_warnings(hermes)

# ========================================
# Tests
# ========================================

if(BUILD_TESTING)

    add_executable(hermes_command_test
            test/command_test.c
    )

    target_link_libraries(hermes_command_test PRIVATE
            hermes_core
    )

    hermes_enable_warnings(hermes_command_test)

    add_test(
            NAME CommandTest
            COMMAND hermes_command_test
    )

    add_executable(hermes_apt_backend_test
            test/apt_backend_test.c
    )

    target_link_libraries(hermes_apt_backend_test PRIVATE
            hermes_core
    )

    hermes_enable_warnings(hermes_apt_backend_test)

    add_test(
            NAME AptBackendTest
            COMMAND hermes_apt_backend_test
    )

endif()

# ========================================
# Installation
# ========================================

install(
        TARGETS hermes
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ========================================
# Configuration summary
# ========================================

message(STATUS "Hermes version : ${PROJECT_VERSION}")
message(STATUS "Target OS      : ${CMAKE_SYSTEM_NAME}")
message(STATUS "Architecture   : ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "Compiler       : ${CMAKE_C_COMPILER_ID}")
message(STATUS "Build type     : ${CMAKE_BUILD_TYPE}")
message(STATUS "Build testing  : ${BUILD_TESTING}")
message(STATUS "Install prefix : ${CMAKE_INSTALL_PREFIX}")
cmake_minimum_required(VERSION 3.20)

project(SmartRefrigerator
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_HMI "Build the Qt/QML HMI simulator application" ON)
option(BUILD_TESTS "Build the Google Test / Google Mock unit test suite" ON)
option(ENABLE_COVERAGE "Enable gcov/lcov coverage instrumentation" OFF)

# Shared strict warning settings for project targets only (never applied to third-party deps)
add_library(fridge_compile_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fridge_compile_options INTERFACE
        -Wall
        -Wextra
        -Wpedantic
    )
    if(ENABLE_COVERAGE)
        target_compile_options(fridge_compile_options INTERFACE --coverage -O0 -g)
        target_link_options(fridge_compile_options INTERFACE --coverage)
    endif()
endif()

# ── Pure C++17 libraries (zero Qt dependencies) ────────────────────────────
add_subdirectory(src/core)
add_subdirectory(src/services)

# ── Optional Qt/QML HMI Simulator (Qt6 preferred, Qt5.15 fallback) ─────────
if(BUILD_HMI)
    find_package(Qt6 COMPONENTS Core Quick QuickControls2 Gui QUIET)
    if(Qt6_FOUND)
        set(FRIDGE_QT_MAJOR 6)
        message(STATUS "SmartRefrigerator HMI: using Qt6 (${Qt6_VERSION})")
    else()
        find_package(Qt5 5.15 COMPONENTS Core Quick QuickControls2 Gui REQUIRED)
        set(FRIDGE_QT_MAJOR 5)
        message(STATUS "SmartRefrigerator HMI: Qt6 dev packages not found; falling back to Qt5 (${Qt5_VERSION})")
    endif()

    add_subdirectory(src/viewmodels)
    add_subdirectory(src/app)
endif()

# ── Optional Headless Unit Tests (GTest/GMock, zero Qt dependencies) ───────
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

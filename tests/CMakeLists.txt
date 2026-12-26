find_package(GTest CONFIG QUIET)

if(NOT TARGET GTest::gmock)
    if(EXISTS "/usr/src/googletest/CMakeLists.txt")
        message(STATUS "SmartRefrigerator tests: building GTest/GMock from /usr/src/googletest (offline)")
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        add_subdirectory("/usr/src/googletest" "${CMAKE_BINARY_DIR}/googletest" EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        )
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
endif()

add_executable(fridge_core_tests
    test_ntc_converter.cpp
    test_event_queue_and_timers.cpp
    test_fault_manager.cpp
    test_refrigerator_hsm.cpp
)

target_include_directories(fridge_core_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(fridge_core_tests
    PRIVATE
        fridge_core
        fridge_services
        GTest::gmock_main
        fridge_compile_options
)

include(GoogleTest)
gtest_discover_tests(fridge_core_tests)

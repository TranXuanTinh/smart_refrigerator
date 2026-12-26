find_package(Threads REQUIRED)

add_library(fridge_core STATIC
    src/bsw/EventQueue.cpp
    src/bsw/ActiveObject.cpp
    src/bsw/TimerService.cpp
    src/bsw/NtcConverter.cpp
    src/bsw/FaultManager.cpp
    src/app/RefrigeratorHsm.cpp
)

target_include_directories(fridge_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(fridge_core
    PUBLIC
        Threads::Threads
    PRIVATE
        fridge_compile_options
)

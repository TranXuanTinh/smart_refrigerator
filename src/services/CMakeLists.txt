add_library(fridge_services STATIC
    src/ScaledClock.cpp
    src/ThermalPlantSimulator.cpp
    src/SimulatedRefrigeratorHal.cpp
)

target_include_directories(fridge_services
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(fridge_services
    PUBLIC
        fridge_core
    PRIVATE
        fridge_compile_options
)

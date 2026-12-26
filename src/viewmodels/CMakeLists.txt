set(CMAKE_AUTOMOC ON)

add_library(fridge_viewmodels STATIC
    RefrigeratorViewModel.h
    RefrigeratorViewModel.cpp
    SimulationControlViewModel.h
    SimulationControlViewModel.cpp
    DiagnosticsViewModel.h
    DiagnosticsViewModel.cpp
)

target_include_directories(fridge_viewmodels
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(fridge_viewmodels
    PUBLIC
        fridge_core
        fridge_services
        Qt5::Core
    PRIVATE
        Qt5::Quick
        fridge_compile_options
)

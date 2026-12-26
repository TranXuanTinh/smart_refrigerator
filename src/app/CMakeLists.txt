set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

qt5_add_resources(QML_RESOURCES ${CMAKE_SOURCE_DIR}/qml.qrc)

add_executable(smart_fridge_hmi
    main.cpp
    ${QML_RESOURCES}
)

target_link_libraries(smart_fridge_hmi PRIVATE
    fridge_core
    fridge_services
    fridge_viewmodels
    Qt5::Core
    Qt5::Quick
    Qt5::QuickControls2
    Qt5::Gui
    fridge_compile_options
)

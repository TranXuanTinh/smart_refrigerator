set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(FRIDGE_QT_MAJOR EQUAL 6)
    qt_add_resources(QML_RESOURCES ${CMAKE_SOURCE_DIR}/qml.qrc)
    add_executable(smart_fridge_hmi
        main.cpp
        ${QML_RESOURCES}
    )
    target_link_libraries(smart_fridge_hmi PRIVATE
        fridge_core
        fridge_services
        fridge_viewmodels
        Qt6::Core
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Gui
        fridge_compile_options
    )
else()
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
endif()

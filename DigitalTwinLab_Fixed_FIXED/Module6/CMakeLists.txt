cmake_minimum_required(VERSION 3.16)
project(DigitalTwinLab)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core)

add_executable(DigitalTwinLab
    main.cpp
    mainwindow.h             mainwindow.cpp
    LoginWindow.h            LoginWindow.cpp
    UIController.h           UIController.cpp
    DeviceDashboard.h        DeviceDashboard.cpp
    DroneControlPanel.h      DroneControlPanel.cpp
    SimulationControlWindow.h SimulationControlWindow.cpp
    SensorMonitoringWindow.h SensorMonitoringWindow.cpp
    TelemetryViewer.h        TelemetryViewer.cpp
)

target_link_libraries(DigitalTwinLab PRIVATE Qt6::Widgets Qt6::Core)

target_include_directories(DigitalTwinLab PRIVATE
    ${CMAKE_SOURCE_DIR}
)

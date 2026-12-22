cmake_minimum_required(VERSION 3.16)

project(agritech VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Charts
)

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    ml
)

set(PROJECT_SOURCES
    main.cpp

    mainwindow.cpp
    mainwindow.h
    mainwindow.ui

    measurement.h

    datagenerator.h
    datagenerator.cpp

    etlmanager.h
    etlmanager.cpp

    databasemanager.h
    databasemanager.cpp

    kddmanager.h
    kddmanager.cpp

    modelmanager.h
    modelmanager.cpp

    plantanalysismanager.h
    plantanalysismanager.cpp

    reportmanager.h
    reportmanager.cpp

    resources.qrc
)

add_executable(agritech
    ${PROJECT_SOURCES}
)

target_include_directories(agritech PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(agritech PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Sql
    Qt5::Charts
    ${OpenCV_LIBS}
)

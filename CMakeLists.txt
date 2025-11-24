cmake_minimum_required(VERSION 3.16)

project(GradeJournal LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Charts Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Charts Svg)

set(PROJECT_SOURCES
    src/app/main.cpp
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
    src/ui/histogramview.cpp
    src/ui/histogramview.h
    src/core/journal.cpp
    src/core/journal.h
    src/core/statistics.cpp
    src/core/statistics.h
    src/storage/storage.cpp
    src/storage/storage.h
    src/resources.qrc
    src/icon_new.png
    src/icon_open.png
    src/icon_save.png
    src/icon_exit.png
    src/icon_chart.png
    src/icon_report.png
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Charts
    Qt${QT_VERSION_MAJOR}::Svg
)

target_include_directories(${PROJECT_NAME} PRIVATE src src/app src/core src/ui src/storage)

add_executable(gen_samples
    tools/gen_samples.cpp
    src/core/journal.cpp
    src/storage/storage.cpp
    src/core/statistics.cpp
)
target_link_libraries(gen_samples PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
)
target_include_directories(gen_samples PRIVATE src src/core src/storage)

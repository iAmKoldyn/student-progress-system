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

# Installation rules
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# CPack configuration for Windows installer
if(WIN32)
    include(CPack)
    
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_NAME "GradeJournal")
    set(CPACK_PACKAGE_VENDOR "GradeJournal")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Grade Journal Application")
    set(CPACK_PACKAGE_VERSION_MAJOR "1")
    set(CPACK_PACKAGE_VERSION_MINOR "0")
    set(CPACK_PACKAGE_VERSION_PATCH "0")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "GradeJournal")
    set(CPACK_NSIS_MODIFY_PATH ON)
    set(CPACK_NSIS_ENABLE_UNINSTALLER_BEFORE_INSTALL ON)
    set(CPACK_NSIS_DISPLAY_NAME "Grade Journal")
    set(CPACK_NSIS_PACKAGE_NAME "Grade Journal")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\${PROJECT_NAME}.exe")
    set(CPACK_NSIS_HELP_LINK "https://github.com/yourusername/gradejournal")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/yourusername/gradejournal")
    set(CPACK_NSIS_CONTACT "your.email@example.com")
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateShortCut '$SMPROGRAMS\\\\$START_MENU_FOLDER\\\\Grade Journal.lnk' '$INSTDIR\\\\bin\\\\${PROJECT_NAME}.exe'"
    )
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete '$SMPROGRAMS\\\\$START_MENU_FOLDER\\\\Grade Journal.lnk'"
    )
    
    # Install Qt dependencies automatically
    if(QT_VERSION_MAJOR EQUAL 6)
        find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS ${Qt6_DIR}/../../../bin)
    else()
        find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS ${Qt5_DIR}/../../../bin)
    endif()
    
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${WINDEPLOYQT_EXECUTABLE}
            ARGS --release --compiler-runtime --qmldir "${CMAKE_SOURCE_DIR}" "$<TARGET_FILE:${PROJECT_NAME}>"
            COMMENT "Deploying Qt dependencies..."
        )
    endif()
endif()

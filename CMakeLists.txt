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

# Install all DLLs and dependencies from build directory (after windeployqt)
# Note: windeployqt copies DLLs next to the executable in Release/ directory
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
    # Install all DLLs from Release directory
    # This will include Qt DLLs copied by windeployqt
    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Release/
        DESTINATION bin
        FILES_MATCHING
        PATTERN "*.dll"
        PATTERN "*.pdb"
        EXCLUDE
        OPTIONAL
    )
    
    # Install Qt plugins subdirectories (platforms, imageformats, etc.)
    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Release/
        DESTINATION bin
        FILES_MATCHING
        PATTERN "platforms/*.dll"
        PATTERN "imageformats/*.dll"
        PATTERN "styles/*.dll"
        PATTERN "printsupport/*.dll"
        OPTIONAL
    )
endif()

# CPack configuration for Windows installer
if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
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
    
    # Install Visual C++ Redistributable check and prompt
    # Определяем версию VC++ Redistributable в зависимости от компилятора
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "19.30")
            # Visual Studio 2022
            set(VC_REDIST_URL "https://aka.ms/vs/17/release/vc_redist.x64.exe")
        elseif(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "19.20")
            # Visual Studio 2019
            set(VC_REDIST_URL "https://aka.ms/vs/16/release/vc_redist.x64.exe")
        else
            # Visual Studio 2017
            set(VC_REDIST_URL "https://aka.ms/vs/15/release/vc_redist.x64.exe")
        endif()
        
        # Проверяем наличие VC++ Redistributable и предлагаем установить
        set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
            ; Проверяем наличие VC++ Redistributable для VS 2015-2022
            ReadRegStr \\$R0 HKLM \\\"SOFTWARE\\\\Microsoft\\\\VisualStudio\\\\14.0\\\\VC\\\\Runtimes\\\\x64\\\" \\\"Version\\\"
            StrCmp \\$R0 \\\"\\\" 0 vcredist_installed
            ReadRegStr \\$R0 HKLM \\\"SOFTWARE\\\\WOW6432Node\\\\Microsoft\\\\VisualStudio\\\\14.0\\\\VC\\\\Runtimes\\\\x64\\\" \\\"Version\\\"
            StrCmp \\$R0 \\\"\\\" 0 vcredist_installed
            
            ; VC++ Redistributable не найден - предлагаем установить
            MessageBox MB_YESNO|MB_ICONQUESTION \\\"Visual C++ Redistributable не найден. Приложение может не работать без него.\\\\n\\\\nОткрыть страницу загрузки в браузере?\\\" IDNO vcredist_skip
            ExecShell \\\"open\\\" \\\"${VC_REDIST_URL}\\\"
            MessageBox MB_OK \\\"Пожалуйста, установите Visual C++ Redistributable и затем запустите установщик снова.\\\"
            Goto vcredist_done
            
            vcredist_skip:
            MessageBox MB_OK|MB_ICONEXCLAMATION \\\"Внимание: Visual C++ Redistributable не установлен. Приложение может не работать.\\\"
            Goto vcredist_done
            
            vcredist_installed:
            ; VC++ Redistributable уже установлен - всё хорошо
            
            vcredist_done:
        ")
    endif()
    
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
    
    include(CPack)
endif()

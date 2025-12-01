@echo off
REM Скрипт для сборки Windows-версии с установщиком (для использования на Windows)
REM Использование: build_windows_installer.bat [путь_к_qt]

setlocal enabledelayedexpansion

set SCRIPT_DIR=%~dp0
set PROJECT_DIR=%SCRIPT_DIR%
set BUILD_DIR=%PROJECT_DIR%build_windows

REM Определяем путь к Qt
if not "%1"=="" (
    set QT_DIR=%1
) else if not "%QT_DIR%"=="" (
    set QT_DIR=%QT_DIR%
) else (
    echo Ошибка: Не найден путь к Qt. Укажите путь к Qt как аргумент:
    echo   build_windows_installer.bat C:\Qt\6.5.0\msvc2019_64
    echo Или установите переменную окружения QT_DIR
    exit /b 1
)

echo Используется Qt: %QT_DIR%

REM Проверяем наличие необходимых инструментов
where cmake >nul 2>&1
if errorlevel 1 (
    echo Ошибка: cmake не найден. Установите cmake.
    exit /b 1
)

REM Создаем директорию для сборки
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd /d "%BUILD_DIR%"

REM Настройка CMake для Windows
echo Настройка CMake для Windows...
cmake "%PROJECT_DIR%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DQt6_DIR=%QT_DIR%\lib\cmake\Qt6 ^
    -DQt5_DIR=%QT_DIR%\lib\cmake\Qt5

if errorlevel 1 (
    echo Ошибка при настройке CMake
    exit /b 1
)

REM Сборка проекта
echo Сборка проекта...
cmake --build . --config Release

if errorlevel 1 (
    echo Ошибка при сборке проекта
    exit /b 1
)

REM Поиск windeployqt
set WINDEPLOYQT=
if exist "%QT_DIR%\bin\windeployqt.exe" (
    set WINDEPLOYQT=%QT_DIR%\bin\windeployqt.exe
) else (
    where windeployqt >nul 2>&1
    if not errorlevel 1 (
        set WINDEPLOYQT=windeployqt
    )
)

if not "!WINDEPLOYQT!"=="" (
    echo Упаковка Qt зависимостей...
    set EXE_PATH=%BUILD_DIR%\Release\GradeJournal.exe
    if exist "!EXE_PATH!" (
        echo Запуск windeployqt для копирования всех необходимых DLL...
        "!WINDEPLOYQT!" --release --compiler-runtime --qmldir "%PROJECT_DIR%" "!EXE_PATH!"
        if errorlevel 1 (
            echo Предупреждение: windeployqt завершился с ошибкой. Проверьте зависимости вручную.
        ) else (
            echo Qt зависимости успешно упакованы.
            echo Проверка наличия DLL файлов...
            dir /b "%BUILD_DIR%\Release\*.dll" 2>nul
            if errorlevel 1 (
                echo Предупреждение: DLL файлы не найдены в папке Release.
            )
        )
    ) else (
        echo Ошибка: GradeJournal.exe не найден в %BUILD_DIR%\Release\
        exit /b 1
    )
) else (
    echo ОШИБКА: windeployqt не найден. Зависимости Qt не могут быть упакованы автоматически.
    echo Убедитесь, что Qt установлен и путь указан правильно.
    exit /b 1
)

REM Создание установщика с помощью CPack
echo Создание установщика...
cmake --build . --target package

if errorlevel 1 (
    echo Ошибка при создании установщика
    exit /b 1
)

echo.
echo Готово! Установщик находится в: %BUILD_DIR%\
dir /b "%BUILD_DIR%\*.exe" 2>nul || dir /b "%BUILD_DIR%\*.msi" 2>nul

endlocal


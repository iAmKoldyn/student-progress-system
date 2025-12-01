#!/bin/bash

# Скрипт для сборки Windows-версии с установщиком
# Использование: ./build_windows_installer.sh [путь_к_qt]

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$SCRIPT_DIR"
BUILD_DIR="$PROJECT_DIR/build_windows"

# Определяем путь к Qt
if [ -n "$1" ]; then
    QT_DIR="$1"
else
    # Попытка найти Qt автоматически
    if [ -n "$QT_DIR" ]; then
        QT_DIR="$QT_DIR"
    elif [ -d "/usr/lib/x86_64-linux-gnu/qt6" ]; then
        QT_DIR="/usr/lib/x86_64-linux-gnu/qt6"
    elif [ -d "/usr/lib/x86_64-linux-gnu/qt5" ]; then
        QT_DIR="/usr/lib/x86_64-linux-gnu/qt5"
    else
        echo "Ошибка: Не найден путь к Qt. Укажите путь к Qt как аргумент:"
        echo "  ./build_windows_installer.sh /path/to/qt"
        echo "Или установите переменную окружения QT_DIR"
        exit 1
    fi
fi

echo "Используется Qt: $QT_DIR"

# Проверяем наличие необходимых инструментов
if ! command -v cmake &> /dev/null; then
    echo "Ошибка: cmake не найден. Установите cmake."
    exit 1
fi

if ! command -v mingw-w64-x86-64-g++ &> /dev/null && ! command -v x86_64-w64-mingw32-g++ &> /dev/null; then
    echo "Предупреждение: MinGW-w64 не найден. Для кросс-компиляции установите:"
    echo "  sudo apt-get install mingw-w64"
fi

# Создаем директорию для сборки
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Настройка CMake для Windows
echo "Настройка CMake для Windows..."
cmake "$PROJECT_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
    -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY \
    -DQt6_DIR="$QT_DIR/lib/cmake/Qt6" \
    -DQt5_DIR="$QT_DIR/lib/cmake/Qt5" 2>/dev/null || \
cmake "$PROJECT_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
    -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY

# Сборка проекта
echo "Сборка проекта..."
cmake --build . --config Release

# Поиск windeployqt
WINDEPLOYQT=""
if [ -f "$QT_DIR/bin/windeployqt.exe" ]; then
    WINDEPLOYQT="$QT_DIR/bin/windeployqt.exe"
elif [ -f "$QT_DIR/bin/windeployqt" ]; then
    WINDEPLOYQT="$QT_DIR/bin/windeployqt"
elif command -v windeployqt &> /dev/null; then
    WINDEPLOYQT="windeployqt"
fi

if [ -n "$WINDEPLOYQT" ]; then
    echo "Упаковка Qt зависимостей..."
    EXE_PATH="$BUILD_DIR/Release/GradeJournal.exe"
    if [ -f "$EXE_PATH" ]; then
        wine "$WINDEPLOYQT" --release --compiler-runtime --qmldir "$PROJECT_DIR" "$EXE_PATH" || \
        "$WINDEPLOYQT" --release --compiler-runtime --qmldir "$PROJECT_DIR" "$EXE_PATH"
    fi
else
    echo "Предупреждение: windeployqt не найден. Зависимости Qt нужно будет добавить вручную."
fi

# Создание установщика с помощью CPack
echo "Создание установщика..."
cmake --build . --target package

echo ""
echo "Готово! Установщик находится в: $BUILD_DIR/"
ls -lh "$BUILD_DIR"/*.exe 2>/dev/null || ls -lh "$BUILD_DIR"/*.msi 2>/dev/null || echo "Проверьте директорию $BUILD_DIR"


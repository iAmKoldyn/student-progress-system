# Создание установщика для Windows

Это руководство описывает процесс создания установщика Windows (.exe) для приложения GradeJournal с автоматической установкой всех зависимостей.

## Требования

### Для сборки на Windows:
- CMake 3.16 или выше
- Qt 5 или Qt 6 (с модулями Widgets, Charts, Svg)
- Компилятор MinGW или MSVC
- NSIS (Nullsoft Scriptable Install System) - обычно устанавливается вместе с CMake

### Для кросс-компиляции с Linux:
- CMake 3.16 или выше
- MinGW-w64: `sudo apt-get install mingw-w64`
- Qt для Windows (можно скачать с qt.io)
- Wine (опционально, для запуска windeployqt)

## Сборка установщика

### Вариант 1: Сборка на Windows

1. Откройте командную строку (cmd) или PowerShell в директории проекта

2. Запустите скрипт сборки:
   ```cmd
   build_windows_installer.bat C:\Qt\6.5.0\msvc2019_64
   ```
   Замените путь на Qt на ваш путь установки Qt.

   Или установите переменную окружения `QT_DIR`:
   ```cmd
   set QT_DIR=C:\Qt\6.5.0\msvc2019_64
   build_windows_installer.bat
   ```

3. После завершения сборки установщик будет находиться в папке `build_windows/` с именем `GradeJournal-1.0.0-win64.exe`

### Вариант 2: Ручная сборка на Windows

1. Создайте директорию для сборки:
   ```cmd
   mkdir build_windows
   cd build_windows
   ```

2. Настройте CMake:
   ```cmd
   cmake .. -DCMAKE_BUILD_TYPE=Release -DQt6_DIR=C:\Qt\6.5.0\msvc2019_64\lib\cmake\Qt6
   ```

3. Соберите проект:
   ```cmd
   cmake --build . --config Release
   ```

4. Упакуйте Qt зависимости (автоматически выполняется при сборке, но можно запустить вручную):
   ```cmd
   C:\Qt\6.5.0\msvc2019_64\bin\windeployqt.exe --release --compiler-runtime --qmldir .. Release\GradeJournal.exe
   ```

5. Создайте установщик:
   ```cmd
   cmake --build . --target package
   ```

### Вариант 3: Кросс-компиляция с Linux

1. Установите необходимые пакеты:
   ```bash
   sudo apt-get install mingw-w64 cmake
   ```

2. Скачайте и распакуйте Qt для Windows в доступное место

3. Запустите скрипт:
   ```bash
   ./build_windows_installer.sh /path/to/qt/windows
   ```

## Что включает установщик

Установщик автоматически включает:
- Исполняемый файл `GradeJournal.exe`
- Все необходимые DLL библиотеки Qt (Widgets, Charts, Svg)
- Visual C++ Runtime (если используется MSVC)
- Создает ярлык в меню "Пуск"
- Добавляет опцию удаления в "Программы и компоненты"

## Настройка установщика

Вы можете настроить параметры установщика в файле `CMakeLists.txt`, изменив следующие переменные:

- `CPACK_PACKAGE_VERSION_MAJOR/MINOR/PATCH` - версия приложения
- `CPACK_NSIS_DISPLAY_NAME` - отображаемое имя
- `CPACK_NSIS_HELP_LINK` - ссылка на помощь
- `CPACK_NSIS_CONTACT` - контактная информация

## Решение проблем

### Ошибка: "windeployqt: команда не найдена"
- Убедитесь, что путь к Qt указан правильно
- Проверьте, что `windeployqt.exe` существует в `Qt_DIR/bin/`
- На Windows добавьте путь к Qt в переменную окружения PATH

### Ошибка: "NSIS не найден"
- Установите NSIS: https://nsis.sourceforge.io/Download
- Или используйте другой генератор CPack (например, ZIP)

### Зависимости не упаковываются
- Убедитесь, что `windeployqt` запускается успешно
- Проверьте, что все необходимые модули Qt установлены
- Вручную скопируйте недостающие DLL в папку с exe перед созданием установщика

### Для других генераторов CPack

Если NSIS недоступен, можно использовать другие генераторы:

```cmake
set(CPACK_GENERATOR "ZIP")  # Простой ZIP архив
# или
set(CPACK_GENERATOR "7Z")   # 7-Zip архив
```

Затем запустите `cmake --build . --target package`








#!/bin/sh
# Считаем покрытие на macOS с Apple Clang и CMake.
set -eu # Останавливаемся при ошибке или обращении к незаданной переменной.

# 1. Подготовка путей
cd "$(dirname "$0")" # Переходим в папку проекта, где лежит скрипт.

build_dir=build/coverage # Отдельная папка для сборки с покрытием.
test_program="$build_dir/tests/support_tests" # Исполняемый файл тестов.
gui_tests="$build_dir/gui/support_gui_tests" # Исполняемый файл тестов окна.
report_dir=reports/test-coverage # Папка с HTML-отчётом.

test_profile="$build_dir/tests.profraw" # Счётчики после прогона тестов.
gui_profile="$build_dir/gui-tests.profraw" # Счётчики после прогона тестов окна.
merged_profile="$build_dir/all.profdata" # Общие данные для отчёта.

# 2. Сборка со счётчиками покрытия
# Передаём компилятору флаги для подсчёта выполнений и привязки к строкам кода.
coverage_flags="-fprofile-instr-generate -fcoverage-mapping \"-fcoverage-prefix-map=$PWD=.\"" # В отчёте используем пути от каталога проекта.
cmake -S . \
    -B "$build_dir" \
    -DBUILD_GUI=ON \
    -DBUILD_TESTS=ON \
    -DCMAKE_CXX_FLAGS="$coverage_flags" \
    "$@"

cmake --build "$build_dir" -j4 # Собираем приложение и тесты в отдельной папке.

# 3. Запуск обоих наборов тестов
LLVM_PROFILE_FILE="$test_profile" "$test_program" # Записываем покрытие тестов.
QT_QPA_PLATFORM=offscreen LLVM_PROFILE_FILE="$gui_profile" "$gui_tests" # Тестируем окно без вывода на экран.

# 4. Объединение результатов
xcrun llvm-profdata merge -sparse \
    "$test_profile" \
    "$gui_profile" \
    -o "$merged_profile"

# 5. Отчёт по исходникам курсовой
# Убираем из отчёта внешние зависимости, сборочные файлы и код самих тестов.
set -- "$test_program" \
    -object "$gui_tests" \
    -instr-profile="$merged_profile" \
    -compilation-dir=. \
    -ignore-filename-regex='^/|(^|/)(build|tests)/|^gui/test_'

xcrun llvm-cov report "$@" # Печатаем сводную таблицу для быстрого просмотра.
xcrun llvm-cov show -format=html -output-dir="$report_dir" -show-branches=count \
    -project-title="Покрытие тестами" "$@" # Показываем подсветку строк и счётчики ветвей.
python3 pack_report.py --coverage "$report_dir" # Собираем HTML-файл со сводкой на русском.

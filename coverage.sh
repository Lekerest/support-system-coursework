#!/bin/sh
# Считаем покрытие на macOS с Apple Clang и CMake.
set -eu # Останавливаемся при ошибке или обращении к незаданной переменной.

# 1. Подготовка путей
cd "$(dirname "$0")" # Переходим в папку проекта, где лежит скрипт.

build_dir=build/coverage # Отдельная папка для сборки с покрытием.
test_program="$build_dir/tests/support_tests" # Исполняемый файл тестов.
main_program="$build_dir/support_system" # Исполняемый файл приложения.

test_profile="$build_dir/tests.profraw" # Счётчики после прогона тестов.
main_profile="$build_dir/main.profraw" # Счётчики после запуска меню.
merged_profile="$build_dir/all.profdata" # Общие данные для отчёта.

# 2. Сборка со счётчиками покрытия
# Передаём компилятору флаги для подсчёта выполнений и привязки к строкам кода.
cmake -S . \
    -B "$build_dir" \
    -DBUILD_TESTS=ON \
    -DCMAKE_CXX_FLAGS="-fprofile-instr-generate -fcoverage-mapping" \
    "$@"

cmake --build "$build_dir" -j4 # Собираем приложение и тесты в отдельной папке.

# 3. Запуск тестов и приложения
LLVM_PROFILE_FILE="$test_profile" "$test_program" # Записываем покрытие тестов.

# Подаём 0, чтобы приложение открыло меню и сразу вышло. Вывод меню скрываем.
printf '0\n' | LLVM_PROFILE_FILE="$main_profile" "$main_program" >/dev/null

# 4. Объединение результатов
xcrun llvm-profdata merge -sparse \
    "$test_profile" \
    "$main_profile" \
    -o "$merged_profile"

# 5. Отчёт по исходникам курсовой
xcrun llvm-cov report "$test_program" \
    -object "$main_program" \
    -instr-profile="$merged_profile" \
    ./*.cpp ./*.h

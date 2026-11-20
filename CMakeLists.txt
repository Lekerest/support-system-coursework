cmake_minimum_required(VERSION 3.16) # Задаём минимальную версию CMake.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Export compiler commands for the editor") # Записываем флаги и пути к заголовкам для редактора.
project(SupportSystem LANGUAGES CXX) # Создаём проект системы поддержки.

set(CMAKE_CXX_STANDARD 17) # Используем пройденный стандарт C++17.
set(CMAKE_CXX_STANDARD_REQUIRED ON) # Требуем поддержку выбранного стандарта.
set(CMAKE_CXX_EXTENSIONS OFF) # Отключаем расширения компилятора.

if(MSVC) # Указываем кодировку отдельно для компилятора Visual Studio.
    add_compile_options(/utf-8) # Компилируем русский текст в UTF-8.
endif()

add_library(support_lib Types.cpp User.cpp SupportAgent.cpp Ticket.cpp SupportSystem.cpp SupportSystemFile.cpp Console.cpp) # Собираем реализацию в библиотеку для программы и тестов.
target_include_directories(support_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}) # Передаём путь к заголовкам зависимым целям.
add_executable(support_system main.cpp) # Создаём исполняемую программу.
target_link_libraries(support_system PRIVATE support_lib) # Подключаем реализацию системы.

option(BUILD_TESTS "Build Google Test tests" ON) # Позволяем собирать программу без тестов.
if(BUILD_TESTS) # Подключаем тесты при включённой опции.
    enable_testing() # Разрешаем запуск через CTest.
    add_subdirectory(tests) # Подключаем проверки программы.
endif()

option(BUILD_GUI "Build the Qt Widgets interface" OFF) # Подключаем Qt для оконной версии.
if(BUILD_GUI) # Добавляем оконную версию только при включённой опции.
    add_subdirectory(gui) # Подключаем настройки сборки окна и его тестов.
endif()

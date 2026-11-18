if(POLICY CMP0135) # Проверяем поддержку правила распаковки архивов.
    cmake_policy(SET CMP0135 NEW) # Используем актуальное время извлечения архива.
endif()

include(FetchContent) # Подключаем уже знакомый способ получения Google Test.
FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip) # Используем ту же версию, что в лабораторных.
FetchContent_MakeAvailable(googletest) # Добавляем Google Test в сборку.

add_executable(support_tests test_domain.cpp test_system.cpp test_storage.cpp test_console.cpp) # Собираем проверки данных, операций, файлов и меню.
target_link_libraries(support_tests PRIVATE support_lib GTest::gtest_main) # Подключаем систему и готовую точку входа тестов.
add_test(NAME support_tests COMMAND support_tests) # Регистрируем запуск набора в CTest.

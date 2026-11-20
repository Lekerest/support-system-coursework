find_package(Qt6 REQUIRED COMPONENTS Widgets) # Используем окна и формы Qt 6.

add_library(support_gui_window MainWindow.cpp) # Собираем окно для приложения и его теста.
target_link_libraries(support_gui_window PUBLIC support_lib Qt6::Widgets) # Подключаем общую модель и виджеты Qt.

add_executable(support_system_gui WIN32 MACOSX_BUNDLE main.cpp) # Собираем отдельное оконное приложение.
target_link_libraries(support_system_gui PRIVATE support_gui_window) # Подключаем главное окно к приложению.

if(BUILD_TESTS) # Добавляем проверки окна при включённых тестах.
    add_executable(support_gui_tests test_main_window.cpp) # Собираем GUI-тесты с собственной точкой входа.
    target_link_libraries(support_gui_tests PRIVATE support_gui_window GTest::gtest) # Подключаем окно и проверки Google Test.
    add_test(NAME support_gui_tests COMMAND support_gui_tests) # Регистрируем запуск GUI-тестов в CTest.
    set_tests_properties(support_gui_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20) # Запускаем без показа окон и задаём предел времени.
endif()

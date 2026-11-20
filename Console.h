/** @file Console.h
 *  @brief Команды консольного меню.
 */
#pragma once // Подключаем заголовок только один раз.

#include <istream> // Подключаем поток входных команд.
#include <ostream> // Подключаем поток сообщений пользователю.
#include "SupportSystem.h" // Подключаем операции системы поддержки.

void runConsole(SupportSystem& system, std::istream& in, std::ostream& out); ///< Запускаем меню с заданными потоками для работы и тестов.

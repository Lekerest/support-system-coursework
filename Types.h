/** @file Types.h
 *  @brief Категории, статусы и правила проверки полей.
 */
#pragma once

#include <string>

/// @brief Направление обращения.
enum class Category
{
    Technical = 1, ///< Техническая проблема.
    Account = 2, ///< Работа с учётной записью.
    Other = 3 ///< Остальные обращения.
};

/// @brief Этап обработки заявки.
enum class Status
{
    New = 0, ///< Исполнитель ещё не назначен.
    Assigned = 1, ///< Исполнитель выбран.
    InProgress = 2, ///< Выполнение началось.
    Closed = 3 ///< Обработка завершена.
};

bool isValidCategory(Category category); ///< Проверяет допустимость категории.
bool isValidStatus(Status status); ///< Проверяет допустимость статуса.
std::string categoryName(Category category); ///< Русское название категории.
std::string statusName(Status status); ///< Русское название статуса.
Category categoryFromInt(int value); ///< Преобразует код с проверкой.
Status statusFromInt(int value); ///< Преобразует код с проверкой.
void validateText(const std::string& value, const std::string& fieldName); ///< Проверяет непустой однострочный текст.

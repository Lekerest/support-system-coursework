#pragma once

#include <string>

enum class Category // Направление обращения.
{
    Technical = 1, // Техническая проблема.
    Account = 2, // Работа с учётной записью.
    Other = 3 // Остальные обращения.
};

enum class Status // Этап обработки заявки.
{
    New = 0, // Исполнитель ещё не назначен.
    Assigned = 1, // Исполнитель выбран.
    InProgress = 2, // Выполнение началось.
    Closed = 3 // Обработка завершена.
};

bool isValidCategory(Category category); // Проверяет допустимость категории.
bool isValidStatus(Status status); // Проверяет допустимость статуса.
std::string categoryName(Category category); // Русское название категории.
std::string statusName(Status status); // Русское название статуса.
Category categoryFromInt(int value); // Преобразует код с проверкой.
Status statusFromInt(int value); // Преобразует код с проверкой.
void validateText(const std::string& value, const std::string& fieldName); // Проверяет непустой однострочный текст.

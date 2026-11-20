#include "Types.h"

#include <cctype>
#include <stdexcept>

bool isValidCategory(Category category) // Отсекаем значения вне перечисления.
{
    return category == Category::Technical || category == Category::Account || category == Category::Other;
}

bool isValidStatus(Status status) // Разрешаем только четыре этапа.
{
    return status == Status::New || status == Status::Assigned
        || status == Status::InProgress || status == Status::Closed;
}

std::string categoryName(Category category) // Название для консольного вывода.
{
    switch (category)
    {
        case Category::Technical:
            return "Техническая";
        case Category::Account:
            return "Учётная запись";
        case Category::Other:
            return "Другое";
    }
    throw std::invalid_argument("Неизвестная категория");
}

std::string statusName(Status status) // Название для консольного вывода.
{
    switch (status)
    {
        case Status::New:
            return "Новая";
        case Status::Assigned:
            return "Назначена";
        case Status::InProgress:
            return "В работе";
        case Status::Closed:
            return "Закрыта";
    }
    throw std::invalid_argument("Неизвестный статус");
}

Category categoryFromInt(int value) // Проверяем числовой код из ввода или файла.
{
    const Category category = static_cast<Category>(value); // Получаем значение enum, допустимость проверяем ниже.
    if (!isValidCategory(category))
    {
        throw std::invalid_argument("Неизвестная категория");
    }
    return category;
}

Status statusFromInt(int value) // Не допускаем неизвестный сохранённый статус.
{
    const Status status = static_cast<Status>(value); // Получаем значение enum, допустимость проверяем ниже.
    if (!isValidStatus(status))
    {
        throw std::invalid_argument("Неизвестный статус");
    }
    return status;
}

void validateText(const std::string& value, const std::string& fieldName) // Общая проверка текстовых полей.
{
    bool hasText = false;
    for (unsigned char character : value)
    {
        if (character == '\n' || character == '\r' || character == '\0')
        {
            throw std::invalid_argument(fieldName + ": недопустимый символ"); // Сохраняем построчный формат.
        }
        if (!std::isspace(character))
        {
            hasText = true;
        }
    }
    if (!hasText) // Пробелы не считаются содержимым.
    {
        throw std::invalid_argument(fieldName + ": требуется непустой текст");
    }
}

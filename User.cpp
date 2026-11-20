#include "User.h"

#include <ostream>
#include <stdexcept>

User::User(int id, const std::string& name) // Создаём пользователя с корректными данными.
    : id(id), name(name)
{
    if (id <= 0) // Ноль не используется как ID пользователя.
    {
        throw std::invalid_argument("ID пользователя должен быть положительным");
    }
    validateText(name, "Имя");
}

int User::getId() const // Возвращаем номер пользователя.
{
    return id;
}

const std::string& User::getName() const // Читаем имя без копирования строки.
{
    return name;
}

bool User::canHandle(Category) const // Базовая роль не имеет специализаций.
{
    return false; // Обычный пользователь не выполняет заявки.
}

void User::writeTo(std::ostream& out) const // Каждое поле занимает отдельную строку.
{
    out << "USER\n" << id << '\n' << name << '\n';
}

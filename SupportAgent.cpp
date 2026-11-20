#include "SupportAgent.h"

#include <ostream>
#include <stdexcept>

SupportAgent::SupportAgent(int id, const std::string& name, const std::vector<Category>& specializations) // Дополняем данные пользователя.
    : User(id, name), specializations(specializations)
{
    if (specializations.empty()) // Исполнитель должен уметь обрабатывать хотя бы одну категорию.
    {
        throw std::invalid_argument("У исполнителя должна быть хотя бы одна специализация");
    }
    for (std::size_t index = 0; index < specializations.size(); ++index)
    {
        if (!isValidCategory(specializations[index])) // Проверяем даже явно приведённые enum.
        {
            throw std::invalid_argument("Неизвестная специализация");
        }
        for (std::size_t previous = 0; previous < index; ++previous) // Сравниваем категорию с уже проверенными.
        {
            if (specializations[previous] == specializations[index]) // Исключаем дубли категорий.
            {
                throw std::invalid_argument("Специализации не должны повторяться");
            }
        }
    }
}

const std::vector<Category>& SupportAgent::getSpecializations() const // Отдаём список категорий по константной ссылке.
{
    return specializations;
}

bool SupportAgent::canHandle(Category category) const // Полиморфная проверка возможности назначения.
{
    for (Category specialization : specializations)
    {
        if (specialization == category)
        {
            return true; // Исполнитель принимает только знакомые категории.
        }
    }
    return false;
}

void SupportAgent::writeTo(std::ostream& out) const // Сохраняем роль и полный набор специализаций.
{
    out << "AGENT\n" << getId() << '\n' << getName() << '\n' << specializations.size() << '\n'; // После имени пишем число специализаций, затем их коды.
    for (Category specialization : specializations)
    {
        out << static_cast<int>(specialization) << '\n';
    }
}

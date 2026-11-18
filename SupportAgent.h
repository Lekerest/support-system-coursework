#pragma once

#include "User.h"

#include <vector>

class SupportAgent : public User // Исполнитель с набором специализаций.
{
private:
    std::vector<Category> specializations; // Допустимые категории без повторений.

public:
    SupportAgent(int id, const std::string& name, const std::vector<Category>& specializations); // Проверяет специализации.
    const std::vector<Category>& getSpecializations() const; // Даёт список только для чтения.
    bool canHandle(Category category) const override; // Проверяет наличие нужной специализации.
    void writeTo(std::ostream& out) const override; // Записывает AGENT и его категории.
};

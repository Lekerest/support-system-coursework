/** @file User.h
 *  @brief Пользователь службы поддержки.
 */
#pragma once

#include "Types.h"

#include <iosfwd>
#include <string>

/// @brief Пользователь, который может подать обращение.
class User
{
private:
    int id; ///< Положительный идентификатор пользователя.
    std::string name; ///< Имя с сохранением пробелов.

public:
    User(int id, const std::string& name); ///< Проверяет ID и имя при создании.
    virtual ~User() = default; ///< Позволяет удалять исполнителя через User.
    int getId() const; ///< Возвращает ID пользователя.
    const std::string& getName() const; ///< Возвращает имя без копирования.
    virtual bool canHandle(Category category) const; ///< Обычный пользователь не выполняет заявки.
    virtual void writeTo(std::ostream& out) const; ///< Записывает данные с меткой USER.
};

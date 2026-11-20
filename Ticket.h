/** @file Ticket.h
 *  @brief Данные заявки и допустимые операции над ней.
 */
#pragma once

#include "Types.h"

#include <string>

/// @brief Обращение с контролем допустимых переходов статуса.
class Ticket
{
private:
    int id; ///< Положительный ID заявки.
    int requesterId; ///< ID автора обращения.
    std::string title; ///< Краткая тема заявки.
    std::string description; ///< Подробное описание проблемы.
    Category category; ///< Направление обработки.
    Status status; ///< Текущий этап обработки.
    int assigneeId; ///< ID исполнителя; у новой заявки равен нулю.

public:
    Ticket(int id, int requesterId, const std::string& title, const std::string& description,
        Category category, Status status = Status::New, int assigneeId = 0); ///< Создаёт или восстанавливает корректную заявку.
    int getId() const; ///< Возвращает ID заявки.
    int getRequesterId() const; ///< Возвращает ID автора.
    const std::string& getTitle() const; ///< Возвращает тему без копирования.
    const std::string& getDescription() const; ///< Возвращает описание без копирования.
    Category getCategory() const; ///< Возвращает категорию.
    Status getStatus() const; ///< Возвращает текущий статус.
    int getAssigneeId() const; ///< Возвращает ID исполнителя или ноль.
    bool isBeforeStart() const; ///< Новую или назначенную заявку ещё можно менять.
    void classify(Category category); ///< Меняет категорию до начала выполнения.
    void assign(int agentId); ///< Назначает или заменяет исполнителя до начала работы.
    void unassign(); ///< Снимает назначение и возвращает статус New.
    void start(); ///< Начинает выполнение назначенной заявки.
    void close(); ///< Закрывает выполняемую заявку.
    void reopen(); ///< Возвращает закрытую заявку в статус «Назначена» с прежним исполнителем.
};

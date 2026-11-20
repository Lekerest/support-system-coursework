#include "Ticket.h"

#include <stdexcept>

Ticket::Ticket(int id, int requesterId, const std::string& title, const std::string& description,
    Category category, Status status, int assigneeId) // Проверяем новую или восстановленную заявку.
    : id(id), requesterId(requesterId), title(title), description(description),
      category(category), status(status), assigneeId(assigneeId)
{
    if (id <= 0 || requesterId <= 0) // Ссылки и ID заявки должны быть положительными.
    {
        throw std::invalid_argument("ID заявки и автора должны быть положительными");
    }
    validateText(title, "Тема");
    validateText(description, "Описание");
    if (!isValidCategory(category) || !isValidStatus(status)) // Не принимаем неизвестные коды.
    {
        throw std::invalid_argument("Неизвестная категория или статус заявки");
    }
    if ((status == Status::New && assigneeId != 0) || (status != Status::New && assigneeId <= 0)) // Только у новой заявки номер исполнителя равен нулю.
    {
        throw std::invalid_argument("Исполнитель не соответствует статусу заявки"); // Проверяем и восстановленные заявки.
    }
}

int Ticket::getId() const // Возвращаем номер заявки.
{
    return id;
}

int Ticket::getRequesterId() const // Возвращаем номер автора.
{
    return requesterId;
}

const std::string& Ticket::getTitle() const // Читаем тему без копирования строки.
{
    return title;
}

const std::string& Ticket::getDescription() const // Читаем описание без копирования строки.
{
    return description;
}

Category Ticket::getCategory() const // Возвращаем категорию заявки.
{
    return category;
}

Status Ticket::getStatus() const // Возвращаем текущий статус.
{
    return status;
}

int Ticket::getAssigneeId() const // Возвращаем номер исполнителя или 0.
{
    return assigneeId;
}

bool Ticket::isBeforeStart() const // Проверяем, что выполнение ещё не началось.
{
    return status == Status::New || status == Status::Assigned;
}

void Ticket::classify(Category category) // Классифицируем до начала выполнения.
{
    if (!isValidCategory(category)) // Проверяем вход до изменения объекта.
    {
        throw std::invalid_argument("Неизвестная категория");
    }
    if (!isBeforeStart())
    {
        throw std::logic_error("Категорию можно менять только до начала выполнения");
    }
    this->category = category; // Изменяем объект только после всех проверок.
}

void Ticket::assign(int agentId) // Назначаем исполнителя с переходом в Assigned.
{
    if (agentId <= 0) // Нулевой ID допустим только при отсутствии назначения.
    {
        throw std::invalid_argument("ID исполнителя должен быть положительным");
    }
    if (!isBeforeStart()) // После начала работы переназначение запрещено.
    {
        throw std::logic_error("Назначение возможно только до начала выполнения");
    }
    assigneeId = agentId;
    status = Status::Assigned;
}

void Ticket::unassign() // Возвращаем назначенную заявку в очередь новых.
{
    if (status != Status::Assigned) // Снять можно только ещё не начатое назначение.
    {
        throw std::logic_error("Снять исполнителя можно только у назначенной заявки");
    }
    assigneeId = 0; // Сбрасываем исполнителя при возврате в очередь.
    status = Status::New;
}

void Ticket::start() // Начинаем работу с сохранением исполнителя.
{
    if (status != Status::Assigned)
    {
        throw std::logic_error("Начать выполнение можно только у назначенной заявки");
    }
    status = Status::InProgress;
}

void Ticket::close() // Завершаем только выполняемую заявку.
{
    if (status != Status::InProgress)
    {
        throw std::logic_error("Закрыть можно только выполняемую заявку");
    }
    status = Status::Closed;
}

void Ticket::reopen() // Открываем снова только закрытую заявку.
{
    if (status != Status::Closed)
    {
        throw std::logic_error("Повторно открыть можно только закрытую заявку");
    }
    status = Status::Assigned; // Оставляем прежнего исполнителя, работу можно начать заново.
}

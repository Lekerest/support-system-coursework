#include "SupportSystem.h"
#include "SupportAgent.h"

#include <limits>
#include <stdexcept>

SupportSystem::SupportSystem() : nextUserId(1), nextTicketId(1) // Начинаем обе нумерации с единицы.
{
}

int SupportSystem::addUser(const std::string& name) // Создаём обычного пользователя.
{
    if (nextUserId == std::numeric_limits<int>::max()) // Не допускаем переполнения следующего ID.
    {
        throw std::overflow_error("Номера пользователей закончились");
    }
    const int id = nextUserId;
    users.push_back(std::make_unique<User>(id, name));
    ++nextUserId; // Продвигаем номер только после добавления.
    return id;
}

int SupportSystem::addAgent(const std::string& name, const std::vector<Category>& specializations) // Создаём исполнителя.
{
    if (nextUserId == std::numeric_limits<int>::max()) // Нумерация общая для всех пользователей.
    {
        throw std::overflow_error("Номера пользователей закончились");
    }
    const int id = nextUserId;
    users.push_back(std::make_unique<SupportAgent>(id, name, specializations));
    ++nextUserId;
    return id;
}

int SupportSystem::registerTicket(int requesterId, const std::string& title,
    const std::string& description, Category category) // Регистрируем обращение существующего автора.
{
    getUser(requesterId); // Проверяем существование автора.
    if (nextTicketId == std::numeric_limits<int>::max()) // Проверяем предел до добавления заявки.
    {
        throw std::overflow_error("Номера заявок закончились");
    }
    const int id = nextTicketId;
    tickets.push_back(Ticket(id, requesterId, title, description, category));
    ++nextTicketId;
    return id;
}

const User* SupportSystem::findUser(int id) const
{
    for (const std::unique_ptr<User>& user : users)
    {
        if (user->getId() == id)
        {
            return user.get();
        }
    }
    return nullptr;
}

const User& SupportSystem::getUser(int id) const
{
    const User* user = findUser(id);
    if (user == nullptr)
    {
        throw std::out_of_range("Пользователь не найден");
    }
    return *user;
}

std::size_t SupportSystem::findTicketIndex(int id) const
{
    for (std::size_t index = 0; index < tickets.size(); ++index)
    {
        if (tickets[index].getId() == id)
        {
            return index;
        }
    }
    return tickets.size(); // Такой индекс за пределами массива означает, что заявки нет.
}

const Ticket& SupportSystem::getTicket(int id) const
{
    const std::size_t index = findTicketIndex(id);
    if (index == tickets.size())
    {
        throw std::out_of_range("Заявка не найдена");
    }
    return tickets[index];
}

Ticket& SupportSystem::editTicket(int id)
{
    const std::size_t index = findTicketIndex(id);
    if (index == tickets.size())
    {
        throw std::out_of_range("Заявка не найдена");
    }
    return tickets[index];
}

std::vector<const User*> SupportSystem::getUsers() const // Возвращаем указатели для чтения без передачи владения.
{
    std::vector<const User*> result;
    for (const std::unique_ptr<User>& user : users)
    {
        result.push_back(user.get());
    }
    return result;
}

const std::vector<Ticket>& SupportSystem::getTickets() const // Открываем список заявок для просмотра.
{
    return tickets;
}

void SupportSystem::classifyTicket(int ticketId, Category category) // Согласуем категорию с текущим исполнителем.
{
    Ticket& ticket = editTicket(ticketId);
    if (!isValidCategory(category))
    {
        throw std::invalid_argument("Неизвестная категория");
    }
    if (!ticket.isBeforeStart()) // После начала работы категория фиксирована.
    {
        throw std::logic_error("Категорию можно менять только до начала работы");
    }
    if (ticket.getStatus() == Status::Assigned && !getUser(ticket.getAssigneeId()).canHandle(category))
    {
        throw std::invalid_argument("Исполнитель не поддерживает новую категорию");
    }
    ticket.classify(category); // Меняем заявку после всех проверок.
}

void SupportSystem::assignTicket(int ticketId, int agentId) // Назначаем подходящего исполнителя.
{
    Ticket& ticket = editTicket(ticketId);
    if (!ticket.isBeforeStart()) // Переназначение допустимо до начала работы.
    {
        throw std::logic_error("Назначать исполнителя можно только до начала работы");
    }
    const User& agent = getUser(agentId);
    if (!agent.canHandle(ticket.getCategory())) // Вызываем виртуальный метод пользователя.
    {
        throw std::invalid_argument("Пользователь не поддерживает категорию заявки");
    }
    ticket.assign(agentId);
}

void SupportSystem::unassignTicket(int ticketId) // Возвращаем назначенную заявку в очередь.
{
    editTicket(ticketId).unassign();
}

void SupportSystem::startTicket(int ticketId) // Начинаем работу по назначенной заявке.
{
    editTicket(ticketId).start();
}

void SupportSystem::closeTicket(int ticketId) // Закрываем выполненную заявку.
{
    editTicket(ticketId).close();
}

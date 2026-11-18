#pragma once // Подключаем заголовок только один раз.

#include <cstddef>
#include <iosfwd>
#include <memory> // Подключаем единоличное владение пользователями.
#include <string> // Подключаем текстовые данные.
#include <vector> // Подключаем коллекции пользователей и заявок.
#include "User.h" // Подключаем общий тип пользователя.
#include "Ticket.h" // Подключаем заявку.

class SupportSystem // Управляем связанными пользователями, исполнителями и заявками.
{
private:
    std::vector<std::unique_ptr<User>> users; // Система владеет пользователями разных классов.
    std::vector<Ticket> tickets; // Система хранит заявки как обычные значения.
    int nextUserId; // Храним следующий свободный номер пользователя.
    int nextTicketId; // Храним следующий свободный номер заявки.

    const User* findUser(int id) const; // Возвращаем nullptr, если номера нет.
    std::size_t findTicketIndex(int id) const; // Если номера нет, возвращаем tickets.size().
    Ticket& editTicket(int id); // Доступ к изменению заявки есть только у системы.
    void writeTo(std::ostream& out) const;
    void readUsers(std::istream& in);
    void readTickets(std::istream& in);

public:
    SupportSystem(); // Начинаем нумерацию с единицы.
    int addUser(const std::string& name); // Добавляем обычного пользователя.
    int addAgent(const std::string& name, const std::vector<Category>& specializations); // Добавляем исполнителя с категориями.
    int registerTicket(int requesterId, const std::string& title, const std::string& description, Category category); // Регистрируем обращение существующего пользователя.
    const User& getUser(int id) const; // Даём прочитать пользователя по номеру.
    const Ticket& getTicket(int id) const; // Даём прочитать заявку по номеру.
    std::vector<const User*> getUsers() const; // Возвращаем список пользователей только для чтения, сохраняя владение внутри системы.
    const std::vector<Ticket>& getTickets() const; // Даём посмотреть список заявок без права изменения.
    void classifyTicket(int ticketId, Category category); // Меняем категорию с проверкой назначенного исполнителя.
    void assignTicket(int ticketId, int agentId); // Назначаем подходящего исполнителя.
    void unassignTicket(int ticketId); // Снимаем назначение до начала работы.
    void startTicket(int ticketId); // Переводим назначенную заявку в работу.
    void closeTicket(int ticketId); // Закрываем заявку после выполнения.
    void saveToFile(const std::string& path) const; // Сохраняем все связанные данные.
    void loadFromFile(const std::string& path); // Заменяем данные только после полной проверки файла.
};

/** @file SupportSystem.h
 *  @brief Учёт пользователей и заявок.
 */
#pragma once // Подключаем заголовок только один раз.

#include <cstddef>
#include <iosfwd>
#include <memory> // Подключаем единоличное владение пользователями.
#include <string> // Подключаем текстовые данные.
#include <vector> // Подключаем коллекции пользователей и заявок.
#include "User.h" // Подключаем общий тип пользователя.
#include "Ticket.h" // Подключаем заявку.

/// @brief Управляем связанными пользователями, исполнителями и заявками.
class SupportSystem
{
private:
    std::vector<std::unique_ptr<User>> users; ///< Система владеет пользователями разных классов.
    std::vector<Ticket> tickets; ///< Система хранит заявки как обычные значения.
    int nextUserId; ///< Храним следующий свободный номер пользователя.
    int nextTicketId; ///< Храним следующий свободный номер заявки.

    const User* findUser(int id) const; ///< Возвращаем nullptr, если номера нет.
    std::size_t findTicketIndex(int id) const; ///< Если номера нет, возвращаем tickets.size().
    Ticket& editTicket(int id); ///< Доступ к изменению заявки есть только у системы.
    void writeTo(std::ostream& out) const; ///< Записываем данные в формате V1.
    void readUsers(std::istream& in); ///< Читаем пользователей перед загрузкой заявок.
    void readTickets(std::istream& in); ///< Читаем заявки и проверяем номера автора и исполнителя.

public:
    SupportSystem(); ///< Начинаем нумерацию с единицы.
    int addUser(const std::string& name); ///< Добавляем обычного пользователя.
    int addAgent(const std::string& name, const std::vector<Category>& specializations); ///< Добавляем исполнителя с категориями.
    int registerTicket(int requesterId, const std::string& title, const std::string& description, Category category); ///< Регистрируем обращение существующего пользователя.
    const User& getUser(int id) const; ///< Даём прочитать пользователя по номеру.
    /// @brief Даём прочитать заявку по номеру.
    /// @return Ссылка на элемент списка. После добавления заявки или успешной загрузки запрашиваем её заново.
    const Ticket& getTicket(int id) const;
    /// @return Указатели для чтения. Действуют до успешной загрузки или уничтожения системы.
    std::vector<const User*> getUsers() const;
    const std::vector<Ticket>& getTickets() const; ///< Даём посмотреть список заявок без права изменения.
    void classifyTicket(int ticketId, Category category); ///< Меняем категорию с проверкой назначенного исполнителя.
    /// @brief Назначает исполнителя новой или уже назначенной заявке.
    /// @param ticketId Номер заявки.
    /// @param agentId Номер пользователя, специализация которого подходит заявке.
    /// @throws std::out_of_range Если номер заявки или пользователя неизвестен.
    /// @throws std::invalid_argument Если пользователь не принимает эту категорию.
    /// @throws std::logic_error Если работа уже началась или завершена.
    void assignTicket(int ticketId, int agentId);
    void unassignTicket(int ticketId); ///< Снимаем назначение до начала работы.
    void startTicket(int ticketId); ///< Переводим назначенную заявку в работу.
    void closeTicket(int ticketId); ///< Закрываем заявку после выполнения.
    void reopenTicket(int ticketId); ///< Возвращаем закрытую заявку прежнему исполнителю.
    /// @brief Сохраняет пользователей и заявки в одном файле формата V1.
    /// @param path Имя файла. Существующий файл заменяется после завершения записи.
    /// @throws std::runtime_error Если путь занят временной папкой или файл не удалось записать.
    void saveToFile(const std::string& path) const;
    /// @brief Проверяет файл V1 и заменяет текущее состояние только при успешном чтении.
    /// @param path Имя ранее сохранённого файла.
    /// @throws std::runtime_error При ошибке чтения или некорректных данных. Текущие заявки сохраняются.
    void loadFromFile(const std::string& path);
};

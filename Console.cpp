#include "Console.h" // Подключаем объявление меню.
#include <exception> // Подключаем общий тип стандартных ошибок.
#include <sstream> // Проверяем числовой ввод через обычный строковый поток.

namespace
{
bool readConsoleText(std::istream& in, std::ostream& out, const std::string& prompt, std::string& value) // Читаем целую строку с пробелами.
{
    out << prompt; // Показываем название вводимого поля.
    if (!std::getline(in, value)) // Конец входного потока завершает текущую форму.
    {
        return false;
    }
    if (!value.empty() && value.back() == '\r') // Поддерживаем команды из текстового файла Windows.
    {
        value.pop_back();
    }
    return true;
}

bool readConsoleNumber(std::istream& in, std::ostream& out, const std::string& prompt, int& value) // Принимаем только одно целое число на строке.
{
    std::string line; // Сначала читаем ввод как текст.
    while (readConsoleText(in, out, prompt, line)) // Повторяем запрос после неправильного ввода.
    {
        std::istringstream parser(line); // Разбираем строку, не меняя состояние основного потока.
        char extra; // Проверяем, что после числа нет постороннего текста.
        if ((parser >> value) && !(parser >> extra)) // Отклоняем слова, переполнение и несколько значений.
        {
            return true;
        }
        out << "Введите целое число.\n"; // Объясняем причину повторного запроса.
    }
    return false; // Не зацикливаем меню при конце ввода.
}

void printConsoleCategories(std::ostream& out) // Показываем доступные категории.
{
    for (int code = 1; code <= 3; ++code) // Номера совпадают с кодами перечисления Category.
    {
        out << code << " — " << categoryName(categoryFromInt(code)) << '\n';
    }
}

void printConsoleUsers(const SupportSystem& system, std::ostream& out) // Показываем справочник и компетенции исполнителей.
{
    const std::vector<const User*> users = system.getUsers(); // Получаем список один раз для всего вывода.
    if (users.empty())
    {
        out << "Пользователей пока нет.\n";
    }
    for (const User* user : users) // Работаем с общим типом без проверки конкретного класса.
    {
        out << '#' << user->getId() << " | " << user->getName();
        bool isAgent = false; // Обычный пользователь не поддерживает ни одной категории.
        for (int code = 1; code <= 3; ++code)
        {
            const Category category = categoryFromInt(code);
            if (user->canHandle(category)) // Виртуальный вызов проверяет компетенции реального объекта.
            {
                out << (isAgent ? ", " : " | исполнитель: ") << categoryName(category);
                isAgent = true;
            }
        }
        if (!isAgent)
        {
            out << " | пользователь";
        }
        out << '\n';
    }
}

void printConsoleTickets(const SupportSystem& system, std::ostream& out)
{
    const std::vector<Ticket>& tickets = system.getTickets();
    if (tickets.empty())
    {
        out << "Заявок пока нет.\n";
    }
    for (const Ticket& ticket : tickets) // Показываем категорию и статус каждой заявки.
    {
        out << '#' << ticket.getId() << " | " << ticket.getTitle() << " | "
            << categoryName(ticket.getCategory()) << " | " << statusName(ticket.getStatus()) << '\n';
    }
}

void printConsoleTicket(const SupportSystem& system, const Ticket& ticket, std::ostream& out) // Показываем карточку заявки.
{
    out << "Заявка #" << ticket.getId() << '\n';
    out << "Тема: " << ticket.getTitle() << '\n';
    out << "Описание: " << ticket.getDescription() << '\n';
    out << "Категория: " << categoryName(ticket.getCategory()) << '\n';
    out << "Статус: " << statusName(ticket.getStatus()) << '\n';
    out << "Автор: " << system.getUser(ticket.getRequesterId()).getName() << " (#" << ticket.getRequesterId() << ")\n";
    if (ticket.getAssigneeId() == 0) // Новая заявка ещё не имеет исполнителя.
    {
        out << "Исполнитель: не назначен\n";
    }
    else
    {
        out << "Исполнитель: " << system.getUser(ticket.getAssigneeId()).getName() << " (#" << ticket.getAssigneeId() << ")\n";
    }
}

void printConsoleMenu(std::ostream& out) // Собираем все доступные команды в одном месте.
{
    out << "\n--- Система учёта обращений ---\n"
        << "1. Добавить пользователя\n"
        << "2. Добавить исполнителя\n"
        << "3. Показать пользователей\n"
        << "4. Зарегистрировать заявку\n"
        << "5. Показать список заявок\n"
        << "6. Посмотреть заявку\n"
        << "7. Изменить категорию заявки\n"
        << "8. Назначить исполнителя\n"
        << "9. Снять назначение\n"
        << "10. Начать выполнение\n"
        << "11. Закрыть заявку\n"
        << "12. Сохранить в файл\n"
        << "13. Загрузить из файла\n"
        << "0. Выход\n";
}

void addConsoleUser(SupportSystem& system, std::istream& in, std::ostream& out)
{
    std::string name;
    if (readConsoleText(in, out, "Имя пользователя: ", name))
    {
        const int id = system.addUser(name);
        out << "Добавлен пользователь #" << id << '\n';
    }
}

void addConsoleAgent(SupportSystem& system, std::istream& in, std::ostream& out)
{
    std::string name;
    int count;
    if (!readConsoleText(in, out, "Имя исполнителя: ", name)
        || !readConsoleNumber(in, out, "Количество категорий (1-3): ", count))
    {
        return;
    }
    if (count < 1 || count > 3)
    {
        out << "Количество категорий должно быть от 1 до 3.\n";
        return;
    }
    printConsoleCategories(out);
    std::vector<Category> categories;
    for (int index = 0; index < count; ++index) // Собираем все категории до добавления исполнителя.
    {
        int code;
        if (!readConsoleNumber(in, out, "Категория исполнителя: ", code))
        {
            return;
        }
        categories.push_back(categoryFromInt(code));
    }
    const int id = system.addAgent(name, categories);
    out << "Добавлен исполнитель #" << id << '\n';
}

void registerConsoleTicket(SupportSystem& system, std::istream& in, std::ostream& out)
{
    int requesterId;
    std::string title;
    std::string description;
    if (!readConsoleNumber(in, out, "Номер автора: ", requesterId)
        || !readConsoleText(in, out, "Тема: ", title)
        || !readConsoleText(in, out, "Описание (одна строка): ", description))
    {
        return;
    }
    printConsoleCategories(out);
    int categoryCode;
    if (readConsoleNumber(in, out, "Категория: ", categoryCode))
    {
        const int id = system.registerTicket(requesterId, title, description, categoryFromInt(categoryCode));
        out << "Зарегистрирована заявка #" << id << '\n';
    }
}

void runTicketCommand(int command, SupportSystem& system, std::istream& in, std::ostream& out)
{
    int ticketId;
    if (!readConsoleNumber(in, out, "Номер заявки: ", ticketId)) // Все эти команды работают с одной заявкой.
    {
        return;
    }
    switch (command)
    {
        case 6:
            printConsoleTicket(system, system.getTicket(ticketId), out);
            break;
        case 7:
        {
            printConsoleCategories(out);
            int code;
            if (readConsoleNumber(in, out, "Новая категория: ", code))
            {
                system.classifyTicket(ticketId, categoryFromInt(code));
                out << "Категория изменена.\n";
            }
            break;
        }
        case 8:
        {
            int agentId;
            if (readConsoleNumber(in, out, "Номер исполнителя: ", agentId))
            {
                system.assignTicket(ticketId, agentId);
                out << "Исполнитель назначен.\n";
            }
            break;
        }
        case 9:
            system.unassignTicket(ticketId);
            out << "Назначение снято.\n";
            break;
        case 10:
            system.startTicket(ticketId);
            out << "Заявка в работе.\n";
            break;
        case 11:
            system.closeTicket(ticketId);
            out << "Заявка закрыта.\n";
            break;
    }
}

void runFileCommand(bool save, SupportSystem& system, std::istream& in, std::ostream& out)
{
    std::string path;
    const std::string prompt = save ? "Файл для сохранения: " : "Файл для загрузки (заменит текущие данные): ";
    if (!readConsoleText(in, out, prompt, path))
    {
        return;
    }
    if (save)
    {
        system.saveToFile(path);
        out << "Данные сохранены.\n";
    }
    else
    {
        system.loadFromFile(path);
        out << "Данные загружены.\n";
    }
}
}

void runConsole(SupportSystem& system, std::istream& in, std::ostream& out)
{
    do
    {
        printConsoleMenu(out);
        int command;
        if (!readConsoleNumber(in, out, "Команда: ", command) || command == 0)
        {
            out << "Работа завершена.\n";
            return;
        }
        try
        {
            switch (command)
            {
                case 1:
                    addConsoleUser(system, in, out);
                    break;
                case 2:
                    addConsoleAgent(system, in, out);
                    break;
                case 3:
                    printConsoleUsers(system, out);
                    break;
                case 4:
                    registerConsoleTicket(system, in, out);
                    break;
                case 5:
                    printConsoleTickets(system, out);
                    break;
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                    runTicketCommand(command, system, in, out);
                    break;
                case 12:
                case 13:
                    runFileCommand(command == 12, system, in, out);
                    break;
                default:
                    out << "Неизвестная команда.\n";
            }
        }
        catch (const std::exception& error) // После ошибки можно выбрать следующую команду.
        {
            out << "Ошибка: " << error.what() << '\n';
        }
    } while (in); // Если ввод оборвался посередине команды, меню больше не выводится.
}

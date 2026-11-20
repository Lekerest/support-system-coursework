#include "Console.h" // Подключаем объявление меню.
#include <algorithm> // Ищем повтор среди уже введённых категорий.
#include <exception> // Подключаем общий тип стандартных ошибок.
#include <sstream> // Проверяем числовой ввод через обычный строковый поток.
#include <stdexcept> // Сообщаем об ошибках ввода через исключения.

namespace // Вспомогательные функции меню используются только в этом файле.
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
        value.pop_back(); // Убираем символ CR в конце строки Windows.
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
        out << "В системе никто не зарегистрирован.\n";
    }
    for (const User* user : users) // Работаем с общим типом без проверки конкретного класса.
    {
        out << '#' << user->getId() << " | " << user->getName();
        bool isAgent = false; // Отмечаем исполнителя, когда найдём и выведем первую специализацию.
        for (int code = 1; code <= 3; ++code) // Выводим только категории, которые пользователь может обрабатывать.
        {
            const Category category = categoryFromInt(code);
            if (user->canHandle(category)) // Виртуальный вызов проверяет компетенции реального объекта.
            {
                out << (isAgent ? ", " : " | исполнитель: ") << categoryName(category);
                isAgent = true;
            }
        }
        if (!isAgent) // Без специализаций показываем обычного пользователя.
        {
            out << " | пользователь";
        }
        out << '\n';
    }
}

void printConsoleTickets(const SupportSystem& system, std::ostream& out) // Показываем краткий список заявок.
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
        << "\nПользователи\n"
        << "   1. Добавить пользователя\n"
        << "   2. Добавить исполнителя\n"
        << "   3. Показать всех\n"
        << "\nЗаявки\n"
        << "   4. Зарегистрировать заявку\n"
        << "   5. Показать список заявок\n"
        << "   6. Посмотреть заявку\n"
        << "\nДействия с заявкой\n"
        << "   7. Изменить категорию заявки\n"
        << "   8. Назначить исполнителя\n"
        << "   9. Снять назначение\n"
        << "  10. Начать выполнение\n"
        << "  11. Закрыть заявку\n"
        << "  12. Открыть закрытую заявку снова\n"
        << "\nФайлы\n"
        << "  13. Сохранить в файл\n"
        << "  14. Загрузить из файла\n"
        << "\n   0. Выход\n\n";
}

void addConsoleUser(SupportSystem& system, std::istream& in, std::ostream& out) // Читаем имя и добавляем пользователя.
{
    std::string name;
    if (readConsoleText(in, out, "Имя пользователя: ", name))
    {
        const int id = system.addUser(name); // Получаем номер нового пользователя.
        out << "Добавлен пользователь #" << id << '\n';
    }
}

void addConsoleAgent(SupportSystem& system, std::istream& in, std::ostream& out) // Читаем имя исполнителя и его специализации.
{
    std::string name;
    if (!readConsoleText(in, out, "Имя исполнителя: ", name))
    {
        return;
    }
    validateText(name, "Имя исполнителя"); // Проверяем имя до выбора специализаций.

    int count;
    if (!readConsoleNumber(in, out, "Количество категорий (1-3): ", count))
    {
        return;
    }
    if (count < 1 || count > 3) // Всего в системе три категории.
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
        const Category category = categoryFromInt(code); // Проверяем номер сразу после ввода.
        if (std::find(categories.begin(), categories.end(), category) != categories.end()) // Останавливаем ввод при повторе категории.
        {
            throw std::invalid_argument("Специализации не должны повторяться");
        }
        categories.push_back(category);
    }
    const int id = system.addAgent(name, categories);
    out << "Добавлен исполнитель #" << id << '\n';
}

void registerConsoleTicket(SupportSystem& system, std::istream& in, std::ostream& out) // Собираем данные заявки из меню.
{
    if (system.getUsers().empty()) // Подсказываем, где добавить автора, и продолжаем ввод.
    {
        out << "Подсказка: пользователей пока нет. Добавить пользователя можно в пункте 1.\n";
    }

    int requesterId;
    if (!readConsoleNumber(in, out, "Номер автора: ", requesterId))
    {
        return;
    }
    try
    {
        system.getUser(requesterId); // Проверяем автора до ввода темы и описания.
    }
    catch (const std::out_of_range&) // При неверном номере автора сразу возвращаемся в меню.
    {
        out << "Ошибка: Автор с номером " << requesterId << " не найден.\n";
        return;
    }

    std::string title;
    if (!readConsoleText(in, out, "Тема: ", title))
    {
        return;
    }
    validateText(title, "Тема"); // После неверной темы описание не спрашиваем.

    std::string description;
    if (!readConsoleText(in, out, "Описание (одна строка): ", description))
    {
        return;
    }
    validateText(description, "Описание"); // Проверяем описание до выбора категории.

    printConsoleCategories(out);
    int categoryCode;
    if (readConsoleNumber(in, out, "Категория: ", categoryCode))
    {
        const int id = system.registerTicket(requesterId, title, description, categoryFromInt(categoryCode)); // Создаём заявку после ввода всех полей.
        out << "Зарегистрирована заявка #" << id << '\n';
    }
}

bool hasMatchingAgent(const SupportSystem& system, Category category) // Ищем исполнителя с нужной специализацией.
{
    for (const User* user : system.getUsers())
    {
        if (user->canHandle(category))
        {
            return true;
        }
    }
    return false;
}

void runTicketCommand(int command, SupportSystem& system, std::istream& in, std::ostream& out) // Выполняем команду для выбранной заявки.
{
    int ticketId;
    if (!readConsoleNumber(in, out, "Номер заявки: ", ticketId)) // Все эти команды работают с одной заявкой.
    {
        return;
    }
    if (command == 7 || command == 8) // Для изменения категории и назначения проверяем заявку до ввода параметров.
    {
        const Ticket& ticket = system.getTicket(ticketId); // Проверяем номер и статус до следующего вопроса.
        if (!ticket.isBeforeStart())
        {
            throw std::logic_error("Менять категорию и исполнителя можно только до начала работы");
        }
        if (command == 8 && !hasMatchingAgent(system, ticket.getCategory())) // Подсказываем про исполнителей, ввод оставляем доступным.
        {
            out << "Подсказка: для категории «" << categoryName(ticket.getCategory())
                << "» пока нет подходящих исполнителей. Добавить исполнителя можно в пункте 2.\n";
        }
    }
    switch (command)
    {
        case 6: // Показать заявку.
            printConsoleTicket(system, system.getTicket(ticketId), out);
            break;
        case 7: // Сменить категорию.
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
        case 8: // Назначить исполнителя.
        {
            int agentId;
            if (readConsoleNumber(in, out, "Номер исполнителя: ", agentId))
            {
                system.assignTicket(ticketId, agentId);
                out << "Исполнитель назначен.\n";
            }
            break;
        }
        case 9: // Снять назначение.
            system.unassignTicket(ticketId);
            out << "Назначение снято.\n";
            break;
        case 10: // Начать выполнение.
            system.startTicket(ticketId);
            out << "Заявка в работе.\n";
            break;
        case 11: // Закрыть заявку.
            system.closeTicket(ticketId);
            out << "Заявка закрыта.\n";
            break;
        case 12: // Открыть заявку снова.
            system.reopenTicket(ticketId);
            out << "Заявка открыта снова. Статус: Назначена.\n";
            break;
    }
}

void runFileCommand(bool save, SupportSystem& system, std::istream& in, std::ostream& out) // Сохраняем или загружаем данные по введённому пути.
{
    std::string path;
    const std::string prompt = save ? "Файл для сохранения: " : "Файл для загрузки (заменит текущие данные): ";
    if (!readConsoleText(in, out, prompt, path))
    {
        return;
    }
    if (save)
    {
        system.saveToFile(path); // Записываем текущее состояние.
        out << "Данные сохранены.\n";
    }
    else
    {
        system.loadFromFile(path); // Восстанавливаем состояние из файла.
        out << "Данные загружены.\n";
    }
}
}

void runConsole(SupportSystem& system, std::istream& in, std::ostream& out) // Читаем команды до выхода из меню.
{
    do
    {
        printConsoleMenu(out);
        int command;
        if (!readConsoleNumber(in, out, "Команда: ", command) || command == 0) // Выходим по команде 0 или в конце ввода.
        {
            out << "Работа завершена.\n";
            return;
        }
        try
        {
            switch (command) // Направляем номер команды в нужную операцию.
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
                case 6: // Показать заявку.
                case 7: // Сменить категорию.
                case 8: // Назначить исполнителя.
                case 9: // Снять назначение.
                case 10: // Начать выполнение.
                case 11: // Закрыть заявку.
                case 12: // Открыть заявку снова.
                    runTicketCommand(command, system, in, out);
                    break;
                case 13:
                case 14:
                    runFileCommand(command == 13, system, in, out); // Команда 13 сохраняет данные, а 14 загружает.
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

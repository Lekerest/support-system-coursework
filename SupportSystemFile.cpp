#include "SupportSystem.h"
#include "SupportAgent.h"

#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace // Функции чтения используются только в этом файле.
{
void validateFilePath(const std::string& path) // Проверяем путь до обращения к файловой системе.
{
    try
    {
        validateText(path, "Путь к файлу");
    }
    catch (const std::invalid_argument& error) // Сообщаем об ошибке входных данных как об ошибке файла.
    {
        throw std::runtime_error(error.what());
    }
}

std::string readLine(std::istream& in) // Читаем одно поле из отдельной строки.
{
    std::string line;
    if (!std::getline(in, line)) // Останавливаем чтение, если обязательного поля нет.
    {
        throw std::runtime_error("Не удалось прочитать поле файла");
    }
    return line;
}

int readInteger(std::istream& in) // Преобразуем строку в целое число.
{
    const std::string line = readLine(in);
    std::istringstream parser(line);
    int value;
    if (!(parser >> value)) // Отклоняем также числа за пределами int.
    {
        throw std::runtime_error("Некорректное число в файле");
    }
    parser >> std::ws; // Пропускаем пробелы после числа.
    if (!parser.eof()) // Отклоняем строку, если после числа остались символы.
    {
        throw std::runtime_error("Лишние символы после числа");
    }
    return value;
}

int readCount(std::istream& in) // Читаем количество записей.
{
    const int count = readInteger(in);
    if (count < 0) // Число записей может быть нулём или больше.
    {
        throw std::runtime_error("Отрицательное число записей");
    }
    return count;
}

int readId(std::istream& in) // Читаем номер пользователя или заявки.
{
    const int id = readInteger(in);
    if (id <= 0 || id == std::numeric_limits<int>::max()) // Оставляем место для следующего ID.
    {
        throw std::runtime_error("Недопустимый номер записи");
    }
    return id;
}
}

void SupportSystem::writeTo(std::ostream& out) const // Записываем данные в формате V1.
{
    out << "SUPPORT_SYSTEM_V1\n" << users.size() << '\n'; // В начале файла пишем версию и количество пользователей.
    for (const std::unique_ptr<User>& user : users)
    {
        user->writeTo(out); // Сохраняем конкретный тип через виртуальный метод.
    }
    out << tickets.size() << '\n'; // После пользователей пишем количество заявок и их поля.
    for (const Ticket& ticket : tickets)
    {
        out << ticket.getId() << '\n' << ticket.getRequesterId() << '\n'
            << ticket.getTitle() << '\n' << ticket.getDescription() << '\n'
            << static_cast<int>(ticket.getCategory()) << '\n'
            << static_cast<int>(ticket.getStatus()) << '\n' << ticket.getAssigneeId() << '\n';
    }
}

void SupportSystem::saveToFile(const std::string& path) const // Сохраняем через временный файл.
{
    validateFilePath(path);
    const std::filesystem::path temporaryDirectory = path + ".tmp"; // Задаём путь к временной папке рядом с файлом сохранения.
    const std::filesystem::path temporaryFile = temporaryDirectory / "state.txt";
    std::error_code directoryError;
    if (!std::filesystem::create_directory(temporaryDirectory, directoryError)) // Только один процесс может создать эту папку.
    {
        throw std::runtime_error("Не удалось создать временную папку. Возможно, путь уже занят");
    }
    std::error_code cleanupError;
    try // При сбое записи или замены убираем временные файлы.
    {
        std::ofstream out(temporaryFile, std::ios::binary);
        if (!out)
        {
            throw std::runtime_error("Не удалось открыть временный файл");
        }
        writeTo(out); // Записываем пользователей и заявки во временный файл.
        out.close(); // Проверяем также отложенную запись при закрытии.
        if (!out)
        {
            throw std::runtime_error("Не удалось записать файл");
        }
        std::error_code renameError;
        std::filesystem::rename(temporaryFile, path, renameError); // Заменяем сохранение после записи целого файла.
        if (renameError)
        {
            throw std::runtime_error("Не удалось заменить файл сохранения");
        }
    }
    catch (...)
    {
        std::filesystem::remove(temporaryFile, cleanupError); // При ошибке убираем незавершённый файл.
        std::filesystem::remove(temporaryDirectory, cleanupError);
        throw; // Сохраняем исходную причину ошибки.
    }
    std::filesystem::remove(temporaryDirectory, cleanupError); // После переименования папка пуста.
}

void SupportSystem::readUsers(std::istream& in) // Восстанавливаем пользователей и исполнителей.
{
    const int userCount = readCount(in);
    for (int index = 0; index < userCount; ++index) // Читаем столько пользователей, сколько указано в файле.
    {
        const std::string type = readLine(in);
        const int id = readId(in);
        const std::string name = readLine(in);
        if (findUser(id) != nullptr) // Двух пользователей с одним номером быть не должно.
        {
            throw std::runtime_error("Повторный номер пользователя");
        }
        if (type == "USER") // По метке создаём обычного пользователя.
        {
            users.push_back(std::make_unique<User>(id, name));
        }
        else if (type == "AGENT") // У исполнителя после имени записаны его категории.
        {
            const int categoryCount = readCount(in);
            if (categoryCount == 0 || categoryCount > 3) // Специализации выбираются из трёх категорий.
            {
                throw std::runtime_error("Недопустимое число специализаций");
            }
            std::vector<Category> specializations;
            for (int categoryIndex = 0; categoryIndex < categoryCount; ++categoryIndex)
            {
                specializations.push_back(categoryFromInt(readInteger(in)));
            }
            users.push_back(std::make_unique<SupportAgent>(id, name, specializations));
        }
        else // Других типов записей в V1 нет.
        {
            throw std::runtime_error("Неизвестный тип пользователя");
        }
        if (id >= nextUserId)
        {
            nextUserId = id + 1; // Продолжаем выдавать номера после наибольшего загруженного.
        }
    }
}

void SupportSystem::readTickets(std::istream& in) // Восстанавливаем заявки и проверяем их связи.
{
    const int ticketCount = readCount(in);
    for (int index = 0; index < ticketCount; ++index) // Читаем все поля заявки в порядке записи.
    {
        const int id = readId(in);
        const int requesterId = readInteger(in);
        const std::string title = readLine(in);
        const std::string description = readLine(in);
        const Category category = categoryFromInt(readInteger(in));
        const Status status = statusFromInt(readInteger(in));
        const int assigneeId = readInteger(in);
        if (findTicketIndex(id) != tickets.size()) // У каждой заявки должен быть свой номер.
        {
            throw std::runtime_error("Повторный номер заявки");
        }
        const Ticket ticket(id, requesterId, title, description, category, status, assigneeId);
        getUser(requesterId); // Автор должен присутствовать в загруженных пользователях.
        if (status != Status::New && !getUser(assigneeId).canHandle(category)) // Проверяем исполнителя у всех заявок, кроме новых.
        {
            throw std::runtime_error("Исполнитель не поддерживает категорию заявки");
        }
        tickets.push_back(ticket); // Добавляем заявку после проверки автора и исполнителя.
        if (id >= nextTicketId)
        {
            nextTicketId = id + 1; // Следующая заявка получит свободный номер.
        }
    }
}

void SupportSystem::loadFromFile(const std::string& path) // Загружаем данные только целиком.
{
    validateFilePath(path);
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        throw std::runtime_error("Не удалось открыть файл");
    }
    SupportSystem loaded; // Все проверки выполняем отдельно от текущих данных.
    try
    {
        if (readLine(in) != "SUPPORT_SYSTEM_V1") // Проверяем версию до чтения записей.
        {
            throw std::runtime_error("Неизвестный формат файла");
        }
        loaded.readUsers(in); // Сначала читаем авторов и исполнителей.
        loaded.readTickets(in); // Затем проверяем заявки и ссылки на пользователей.
        std::string extra;
        if (std::getline(in, extra) || in.bad()) // Не допускаем даже лишнюю пустую строку.
        {
            throw std::runtime_error("Лишние данные или ошибка чтения файла");
        }
    }
    catch (const std::invalid_argument& error) // Сообщаем, что проверка полей загруженной записи не прошла.
    {
        throw std::runtime_error(std::string("Повреждённый файл: ") + error.what());
    }
    catch (const std::out_of_range& error) // Добавляем пояснение, если заявка ссылается на неизвестный номер.
    {
        throw std::runtime_error(std::string("Повреждённая ссылка в файле: ") + error.what());
    }
    users.swap(loaded.users); // Подменяем состояние после всех проверок.
    tickets.swap(loaded.tickets);
    nextUserId = loaded.nextUserId;
    nextTicketId = loaded.nextTicketId;
}

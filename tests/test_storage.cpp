#include <gtest/gtest.h>
#include "SupportSystem.h"
#include "Console.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
class StorageTest : public ::testing::Test // Для каждого теста готовим свой временный каталог.
{
private:
    std::filesystem::path directory; // Каталог, которым владеет этот тест.

protected:
    std::string path; // Путь к файлу внутри временного каталога.

    void SetUp() override // Подбираем свободную папку для файла проверки.
    {
        const std::filesystem::path root = std::filesystem::temp_directory_path();
        for (int number = 1; number <= 100; ++number) // Перебираем имена, пока не создадим свободный каталог.
        {
            const std::filesystem::path candidate = root / ("support-system-test-" + std::to_string(number));
            if (std::filesystem::exists(std::filesystem::symlink_status(candidate)))
            {
                continue; // Оставляем существующие файлы и каталоги на месте.
            }
            if (std::filesystem::create_directory(candidate))
            {
                directory = candidate;
                path = (directory / "state.txt").string();
                return;
            }
        }
        FAIL() << "Не удалось создать каталог для теста";
    }

    void TearDown() override // Чистим временную папку после теста.
    {
        if (!directory.empty())
        {
            std::filesystem::remove_all(directory); // Удаляем только каталог, созданный этим тестом.
        }
    }

    void writeFile(const std::string& data) // Готовим содержимое файла для загрузки.
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << data;
        ASSERT_TRUE(out.good());
    }

    std::string readFile() const // Читаем сохранённый файл целиком для сравнения.
    {
        std::ifstream in(path, std::ios::binary);
        std::ostringstream data;
        data << in.rdbuf(); // Копируем содержимое файла в строковый поток.
        return data.str();
    }
};

const std::string savedState = // Образец формата V1 с пропусками в номерах.
    "SUPPORT_SYSTEM_V1\n2\nUSER\n4\nАнна Петрова\nAGENT\n9\nИван Сидоров\n2\n1\n2\n"
    "1\n7\n4\nОшибка входа\nНе работает вход в систему\n1\n1\n9\n";
}

TEST_F(StorageTest, SavesExactFormatAndReplacesAnExistingFile) // Сравниваем формат V1 и проверяем повторное сохранение.
{
    SupportSystem system;
    system.addUser("Анна Петрова");
    system.addAgent("Иван Сидоров", {Category::Account, Category::Technical});
    const int ticket = system.registerTicket(1, "Ошибка входа", "Не работает вход в систему", Category::Technical);
    system.assignTicket(ticket, 2);
    system.saveToFile(path);
    EXPECT_EQ(readFile(), "SUPPORT_SYSTEM_V1\n2\nUSER\n1\nАнна Петрова\nAGENT\n2\nИван Сидоров\n2\n2\n1\n1\n1\n1\nОшибка входа\nНе работает вход в систему\n1\n1\n2\n");
    system.startTicket(ticket); // Меняем статус перед повторным сохранением.
    system.closeTicket(ticket);
    ASSERT_NO_THROW(system.saveToFile(path));
    SupportSystem loaded;
    loaded.loadFromFile(path);
    EXPECT_EQ(loaded.getTicket(ticket).getStatus(), Status::Closed);
    EXPECT_EQ(loaded.getTicket(ticket).getAssigneeId(), 2);
    EXPECT_FALSE(std::filesystem::exists(path + ".tmp"));
}

TEST_F(StorageTest, LoadsSparseIdsPolymorphicUsersAndContinuesCounters) // Загружаем записи с пропусками в номерах.
{
    writeFile(savedState);
    SupportSystem system;
    system.addUser("Заменяемый пользователь");
    system.loadFromFile(path); // Восстанавливаем данные из подготовленного файла.
    EXPECT_EQ(system.getUsers().size(), 2U);
    EXPECT_EQ(system.getTickets().size(), 1U);
    EXPECT_THROW(system.getUser(1), std::out_of_range);
    EXPECT_FALSE(system.getUser(4).canHandle(Category::Technical));
    EXPECT_TRUE(system.getUser(9).canHandle(Category::Technical));
    EXPECT_TRUE(system.getUser(9).canHandle(Category::Account));
    EXPECT_FALSE(system.getUser(9).canHandle(Category::Other));
    EXPECT_EQ(system.getTicket(7).getTitle(), "Ошибка входа");
    EXPECT_EQ(system.getTicket(7).getDescription(), "Не работает вход в систему");
    EXPECT_EQ(system.getTicket(7).getStatus(), Status::Assigned);
    EXPECT_EQ(system.addUser("Новый пользователь"), 10);
    EXPECT_EQ(system.registerTicket(4, "Ещё вопрос", "Описание", Category::Other), 8);
}

TEST_F(StorageTest, RoundTripsEveryStatusAndEmptySystem) // Сохраняем все четыре статуса и пустую систему.
{
    SupportSystem system;
    system.addUser("Анна");
    system.addAgent("Техник", {Category::Technical});
    for (int index = 1; index <= 4; ++index) // Обрабатываем по одной заявке на каждый статус.
    {
        const int ticket = system.registerTicket(1, "Тема", "Описание", Category::Technical);
        if (index >= 2)
        {
            system.assignTicket(ticket, 2);
        }
        if (index >= 3)
        {
            system.startTicket(ticket);
        }
        if (index >= 4)
        {
            system.closeTicket(ticket);
        }
    }
    system.saveToFile(path);
    SupportSystem loaded;
    loaded.loadFromFile(path);
    for (int index = 1; index <= 4; ++index) // Сравниваем восстановленный статус каждой заявки с исходным.
    {
        EXPECT_EQ(loaded.getTicket(index).getStatus(), static_cast<Status>(index - 1));
        EXPECT_EQ(loaded.getTicket(index).getAssigneeId(), index == 1 ? 0 : 2);
    }
    SupportSystem empty; // Проверяем, что пустое сохранение сбрасывает списки и нумерацию.
    empty.saveToFile(path);
    loaded.loadFromFile(path);
    EXPECT_TRUE(loaded.getUsers().empty());
    EXPECT_TRUE(loaded.getTickets().empty());
    EXPECT_EQ(loaded.addUser("Новый"), 1);
}

TEST_F(StorageTest, RejectsMalformedRecordsWithoutReplacingCurrentState) // Повреждённый файл не должен заменять текущие данные.
{
    const std::vector<std::string> invalidFiles =
    {
        "", "WRONG\n0\n0\n", "SUPPORT_SYSTEM_V1\n-1\n0\n",
        "SUPPORT_SYSTEM_V1\n1x\n", "SUPPORT_SYSTEM_V1\n2147483648\n",
        "SUPPORT_SYSTEM_V1\n1\nUNKNOWN\n1\nИмя\n0\n",
        "SUPPORT_SYSTEM_V1\n1\nUSER\n0\nИмя\n0\n",
        "SUPPORT_SYSTEM_V1\n1\nUSER\n1\n \t\n0\n",
        "SUPPORT_SYSTEM_V1\n2\nUSER\n1\nИмя\nUSER\n1\nДубль\n0\n",
        "SUPPORT_SYSTEM_V1\n1\nAGENT\n1\nИмя\n0\n0\n",
        "SUPPORT_SYSTEM_V1\n1\nAGENT\n1\nИмя\n2\n1\n1\n0\n",
        "SUPPORT_SYSTEM_V1\n1\nAGENT\n1\nИмя\n1\n9\n0\n",
        "SUPPORT_SYSTEM_V1\n0\n-1\n", savedState + "мусор\n",
        savedState.substr(0, savedState.size() - 3)
    };
    SupportSystem system;
    system.addUser("Исходный пользователь");
    system.registerTicket(1, "Исходная тема", "Исходное описание", Category::Other);
    for (const std::string& data : invalidFiles) // Загружаем повреждённые файлы поверх одних и тех же данных.
    {
        SCOPED_TRACE(data); // При падении теста показываем содержимое файла.
        writeFile(data);
        EXPECT_THROW(system.loadFromFile(path), std::runtime_error);
        ASSERT_EQ(system.getUsers().size(), 1U); // Исходный пользователь остался в системе.
        ASSERT_EQ(system.getTickets().size(), 1U);
        EXPECT_EQ(system.getUser(1).getName(), "Исходный пользователь");
        EXPECT_EQ(system.getTicket(1).getTitle(), "Исходная тема");
    }
    EXPECT_EQ(system.addUser("Следующий"), 2);
    EXPECT_EQ(system.registerTicket(1, "Следующая", "Описание", Category::Other), 2);
}

TEST_F(StorageTest, RejectsBadTicketReferencesDuplicatesAndRestoredStates) // Отклоняем неверные ссылки, дубли и статусы заявок.
{
    const std::string prefix = "SUPPORT_SYSTEM_V1\n2\nUSER\n1\nАнна\nAGENT\n2\nТехник\n1\n1\n";
    const std::vector<std::string> invalidTickets =
    {
        "1\n1\n99\nТема\nОписание\n1\n0\n0\n", // Неизвестный автор.
        "1\n1\n1\nТема\nОписание\n1\n1\n99\n", // Неизвестный исполнитель.
        "1\n1\n1\nТема\nОписание\n1\n1\n1\n", // Автор не является исполнителем.
        "1\n1\n1\nТема\nОписание\n2\n3\n2\n", // Категория не поддерживается.
        "1\n1\n1\nТема\nОписание\n9\n0\n0\n",
        "1\n1\n1\nТема\nОписание\n1\n9\n2\n",
        "1\n1\n1\nТема\nОписание\n1\n0\n2\n",
        "1\n1\n1\nТема\nОписание\n1\n1\n0\n",
        "1\n0\n1\nТема\nОписание\n1\n0\n0\n",
        "2\n1\n1\nТема\nОписание\n1\n0\n0\n1\n1\nДубль\nОписание\n1\n0\n0\n"
    };
    SupportSystem system;
    for (const std::string& records : invalidTickets) // Подставляем каждый вариант заявок после корректных пользователей.
    {
        SCOPED_TRACE(records);
        writeFile(prefix + records);
        EXPECT_THROW(system.loadFromFile(path), std::runtime_error);
        EXPECT_TRUE(system.getUsers().empty());
        EXPECT_TRUE(system.getTickets().empty());
    }
}

TEST_F(StorageTest, RejectsMaximumIdsAndPreventsCounterOverflow) // Проверяем границу счётчиков номеров.
{
    const std::string maximum = std::to_string(std::numeric_limits<int>::max());
    const std::string beforeMaximum = std::to_string(std::numeric_limits<int>::max() - 1);
    SupportSystem system;
    writeFile("SUPPORT_SYSTEM_V1\n1\nUSER\n" + maximum + "\nАнна\n0\n");
    EXPECT_THROW(system.loadFromFile(path), std::runtime_error);
    writeFile("SUPPORT_SYSTEM_V1\n1\nUSER\n1\nАнна\n1\n" + maximum + "\n1\nТема\nОписание\n1\n0\n0\n");
    EXPECT_THROW(system.loadFromFile(path), std::runtime_error);
    writeFile("SUPPORT_SYSTEM_V1\n1\nUSER\n" + beforeMaximum + "\nАнна\n1\n" + beforeMaximum + "\n" + beforeMaximum + "\nТема\nОписание\n1\n0\n0\n");
    system.loadFromFile(path); // После загрузки оба счётчика уже достигли предела.
    EXPECT_THROW(system.addUser("Ещё один"), std::overflow_error);
    EXPECT_THROW(system.addAgent("Техник", {Category::Technical}), std::overflow_error);
    EXPECT_THROW(system.registerTicket(std::numeric_limits<int>::max() - 1, "Ещё тема", "Описание", Category::Technical), std::overflow_error);
    EXPECT_EQ(system.getUsers().size(), 1U);
    EXPECT_EQ(system.getTickets().size(), 1U);
}

TEST_F(StorageTest, FileFailuresAreRuntimeErrorsAndKeepExistingData) // Ошибки работы с файлом не должны портить данные.
{
    SupportSystem system;
    system.addUser("Анна");
    std::remove(path.c_str());
    EXPECT_THROW(system.loadFromFile(path), std::runtime_error);
    EXPECT_EQ(system.getUser(1).getName(), "Анна");
    writeFile("Исходный файл");
    ASSERT_TRUE(std::filesystem::create_directory(path + ".tmp")); // Имитируем уже занятый временный путь.
    EXPECT_THROW(system.saveToFile(path), std::runtime_error);
    EXPECT_EQ(readFile(), "Исходный файл");
    std::filesystem::remove(path + ".tmp");
    ASSERT_TRUE(std::filesystem::create_directory(path + ".directory"));
    EXPECT_THROW(system.saveToFile(path + ".directory"), std::runtime_error);
    EXPECT_TRUE(std::filesystem::is_directory(path + ".directory"));
    EXPECT_FALSE(std::filesystem::exists(path + ".directory.tmp"));
}

TEST_F(StorageTest, RejectsInvalidPathsBeforeTouchingFilesOrMemory) // Отклоняем неверные пути до чтения или записи.
{
    const std::vector<std::string> invalidPaths =
    {
        "", " \t", path + "\nother", path + "\rother", path + std::string("\0other", 6)
    };
    for (const std::string& invalidPath : invalidPaths)
    {
        SCOPED_TRACE(invalidPath);
        SupportSystem system;
        system.addUser("Исходный пользователь");
        writeFile(savedState);
        EXPECT_THROW(system.saveToFile(invalidPath), std::runtime_error);
        EXPECT_EQ(readFile(), savedState);
        writeFile(savedState);
        EXPECT_THROW(system.loadFromFile(invalidPath), std::runtime_error);
        EXPECT_EQ(readFile(), savedState);
        EXPECT_EQ(system.getUsers().size(), 1U);
        ASSERT_FALSE(system.getUsers().empty());
        EXPECT_EQ(system.getUsers()[0]->getName(), "Исходный пользователь");
        EXPECT_TRUE(system.getTickets().empty());
        EXPECT_EQ(system.addUser("Следующий пользователь"), 2);
    }
}

TEST_F(StorageTest, OccupiedTemporaryPathPreservesOriginalFileAndExistingObject) // Проверяем сохранность файлов и ссылок на занятом пути.
{
    SupportSystem system;
    system.addUser("Новое состояние");
    const std::string temporaryPath = path + ".tmp";
    const std::string missingPath = path + ".missing";
    for (int kind = 0; kind < 3; ++kind) // Проверяем обычный файл и два варианта символических ссылок.
    {
        SCOPED_TRACE(kind);
        writeFile(savedState);
        const std::string linkTarget = kind == 1 ? path : missingPath; // Проверяем ссылку на обычный файл и ссылку без цели.
        if (kind == 0)
        {
            std::ofstream temporary(temporaryPath);
            temporary << "Занятый временный файл";
        }
        else
        {
            std::filesystem::create_symlink(linkTarget, temporaryPath);
        }
        EXPECT_THROW(system.saveToFile(path), std::runtime_error);
        EXPECT_EQ(readFile(), savedState);
        EXPECT_TRUE(std::filesystem::is_regular_file(std::filesystem::symlink_status(path)));
        if (kind == 0)
        {
            std::ifstream temporary(temporaryPath);
            std::ostringstream contents;
            contents << temporary.rdbuf();
            EXPECT_EQ(contents.str(), "Занятый временный файл");
        }
        else
        {
            const bool linkPreserved = std::filesystem::is_symlink(std::filesystem::symlink_status(temporaryPath));
            EXPECT_TRUE(linkPreserved);
            if (linkPreserved)
            {
                EXPECT_EQ(std::filesystem::read_symlink(temporaryPath).string(), linkTarget);
            }
        }
        EXPECT_FALSE(std::filesystem::exists(missingPath));
        std::remove(path.c_str()); // Удаляем только собственные объекты теста, включая ссылки.
        std::filesystem::remove(temporaryPath);
        std::remove(missingPath.c_str());
    }
}

TEST_F(StorageTest, RestoresSavedUsersFromMenu) // Через меню сохраняем и загружаем список пользователей.
{
    SupportSystem system;
    std::istringstream input("1\nАнна\n13\n" + path + "\n1\nИван\n14\n" + path + "\n0\n");
    std::ostringstream output;
    runConsole(system, input, output);
    ASSERT_EQ(system.getUsers().size(), 1U); // В сохранении был только один пользователь.
    EXPECT_EQ(system.getUser(1).getName(), "Анна");
    EXPECT_NE(output.str().find("Данные загружены"), std::string::npos);
}

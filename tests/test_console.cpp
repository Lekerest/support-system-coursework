#include <gtest/gtest.h> // Подключаем Google Test.
#include <sstream> // Подключаем потоки для проверки меню без ручного ввода.
#include "Console.h" // Подключаем консольный интерфейс.

TEST(ConsoleTest, RegistersAssignsAndClosesTicket) // Проверяем полный сценарий работы через команды меню.
{
    SupportSystem system; // Создаём чистую систему.
    std::istringstream input(
        "1\nИван Петров\n"
        "2\nАнна Соколова\n2\n1\n2\n"
        "4\n1\nНе работает принтер\nПринтер не печатает документы\n1\n"
        "8\n1\n2\n"
        "10\n1\n"
        "11\n1\n"
        "5\n6\n1\n0\n"); // Задаём ввод с пробелами и кириллицей.
    std::ostringstream output; // Собираем сообщения программы.
    runConsole(system, input, output); // Выполняем те же действия, что в терминале.
    ASSERT_EQ(system.getTickets().size(), 1U); // Проверяем, что заявка зарегистрирована.
    EXPECT_EQ(system.getTicket(1).getStatus(), Status::Closed); // Проверяем прохождение всей цепочки статусов.
    EXPECT_EQ(system.getTicket(1).getAssigneeId(), 2); // Сохраняем назначенного исполнителя после закрытия.
    EXPECT_EQ(system.getUser(1).getName(), "Иван Петров"); // Проверяем чтение имени целиком.
    EXPECT_NE(output.str().find("Не работает принтер"), std::string::npos); // Название выводится без потери пробелов.
    EXPECT_NE(output.str().find("Анна Соколова"), std::string::npos); // При просмотре виден исполнитель.
    EXPECT_EQ(output.str().find("Ошибка:"), std::string::npos); // В правильном сценарии нет ошибок операций.
}

TEST(ConsoleTest, RecoversAfterInvalidCommandInput) // Проверяем продолжение работы после неправильного числового ввода.
{
    SupportSystem system; // Создаём чистую систему.
    std::istringstream input("abc\n999999999999999999999\n999\n1\nИван\n0\n"); // Сначала вводим текст, слишком большое число и неизвестную команду.
    std::ostringstream output; // Собираем сообщения меню.
    runConsole(system, input, output); // После ошибок должны дойти до добавления пользователя.
    ASSERT_EQ(system.getUsers().size(), 1U); // Ошибки ввода не останавливают меню.
    EXPECT_EQ(system.getUser(1).getName(), "Иван"); // Правильная команда обработана.
    EXPECT_NE(output.str().find("Введите целое число"), std::string::npos); // Пользователь видит причину неправильного ввода.
    EXPECT_NE(output.str().find("Неизвестная команда"), std::string::npos); // Пользователь видит неизвестный номер команды.
}

TEST(ConsoleTest, InvalidOperationsKeepTicketUnchanged) // Проверяем, что ошибки из модели корректно обрабатываются меню.
{
    SupportSystem system; // Создаём чистую систему.
    std::istringstream input(
        "1\nИван\n"
        "4\n1\nВход в систему\nОшибка при входе\n2\n"
        "8\n1\n1\n"
        "11\n1\n"
        "0\n"); // Пробуем назначить заявителя исполнителем и закрыть новую заявку.
    std::ostringstream output; // Собираем сообщения об ошибках.
    runConsole(system, input, output); // Меню должно продолжить работу до выхода.
    EXPECT_EQ(system.getTicket(1).getStatus(), Status::New); // Неверные операции не меняют статус.
    EXPECT_EQ(system.getTicket(1).getAssigneeId(), 0); // Исполнитель не назначен.
    EXPECT_NE(output.str().find("Ошибка:"), std::string::npos); // Ошибка объясняется пользователю.
}

TEST(ConsoleTest, EndOfInputCancelsIncompleteRegistration) // Проверяем завершение при конце ввода посередине формы.
{
    SupportSystem system; // Создаём чистую систему.
    std::istringstream input("1\nИван\n4\n1\nНезавершённая заявка\n"); // Заканчиваем ввод до описания и категории.
    std::ostringstream output; // Собираем сообщения меню.
    runConsole(system, input, output); // Конец потока должен завершить меню без зависания.
    EXPECT_EQ(system.getUsers().size(), 1U); // Уже добавленный пользователь сохранён.
    EXPECT_TRUE(system.getTickets().empty()); // Незаконченная заявка не зарегистрирована.
}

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

TEST(ConsoleTest, ListsRolesAndReclassifiesAfterUnassignment) // Проверяем роли в списке и смену категории после снятия назначения.
{
    SupportSystem system;
    const int author = system.addUser("Павел");
    const int agent = system.addAgent("Ольга", {Category::Technical, Category::Account});
    const int ticket = system.registerTicket(author, "Печать", "Ошибка", Category::Technical);
    system.assignTicket(ticket, agent); // До запуска меню заявка уже назначена.
    std::istringstream input("3\n9\n1\n7\n1\n3\n6\n1\n0\n"); // Просматриваем роли, снимаем назначение и меняем категорию.
    std::ostringstream output;
    runConsole(system, input, output);
    EXPECT_EQ(system.getTicket(ticket).getCategory(), Category::Other); // Меню сохранило новую категорию.
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::New); // После снятия назначения заявка снова новая.
    EXPECT_NE(output.str().find("Павел | пользователь"), std::string::npos);
    EXPECT_NE(output.str().find("Ольга | исполнитель: Техническая, Учётная запись"), std::string::npos);
    EXPECT_NE(output.str().find("Исполнитель: не назначен"), std::string::npos);
}

TEST(ConsoleTest, UnknownAuthorStopsRegistrationBeforeTitle) // После неверного номера автора возвращаемся в меню.
{
    SupportSystem system;
    std::istringstream input("4\n99\n1\nАнна\n0\n");
    std::ostringstream output;
    runConsole(system, input, output);

    EXPECT_NE(output.str().find("Автор с номером 99 не найден"), std::string::npos);
    EXPECT_EQ(output.str().find("Тема: "), std::string::npos); // После ошибки тему не запрашиваем.
    EXPECT_TRUE(system.getTickets().empty());
    ASSERT_EQ(system.getUsers().size(), 1U);
    EXPECT_EQ(system.getUser(1).getName(), "Анна"); // Следующая команда меню выполнилась.
}

TEST(ConsoleTest, BlankTicketTextStopsBeforeTheNextField) // Проверяем тему и описание сразу после ввода.
{
    SupportSystem system;
    system.addUser("Анна");
    std::istringstream input("4\n1\n  \n4\n1\nПринтер\n \n0\n");
    std::ostringstream output;
    runConsole(system, input, output);

    const std::string messages = output.str();
    const std::size_t titleError = messages.find("Ошибка: Тема:");
    const std::size_t descriptionPrompt = messages.find("Описание (одна строка): ");
    ASSERT_NE(titleError, std::string::npos);
    ASSERT_NE(descriptionPrompt, std::string::npos);
    EXPECT_LT(titleError, descriptionPrompt); // Описание запрашиваем только во второй попытке.
    EXPECT_NE(messages.find("Ошибка: Описание:"), std::string::npos);
    EXPECT_EQ(messages.find("Категория: "), std::string::npos);
    EXPECT_TRUE(system.getTickets().empty());
}

TEST(ConsoleTest, UnavailableTicketsStopBeforeCategoryOrAssignee) // Для отсутствующих и начатых заявок лишние данные не спрашиваем.
{
    SupportSystem system;
    const int author = system.addUser("Анна");
    const int agent = system.addAgent("Иван", {Category::Technical});
    const int ticket = system.registerTicket(author, "Принтер", "Не печатает", Category::Technical);
    system.assignTicket(ticket, agent);
    system.startTicket(ticket);
    std::istringstream input("7\n99\n8\n99\n7\n1\n8\n1\n0\n"); // Повторяем команды для неизвестной заявки и для заявки в работе.
    std::ostringstream output;
    runConsole(system, input, output);

    EXPECT_NE(output.str().find("Заявка не найдена"), std::string::npos);
    EXPECT_NE(output.str().find("только до начала работы"), std::string::npos);
    EXPECT_EQ(output.str().find("Новая категория: "), std::string::npos);
    EXPECT_EQ(output.str().find("Номер исполнителя: "), std::string::npos);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::InProgress);
}

TEST(ConsoleTest, InvalidAgentFieldsStopBeforeFurtherSpecializations) // Пустое имя и повтор категории проверяем по мере ввода.
{
    SupportSystem system;
    std::istringstream input("2\n \n2\nИван\n3\n1\n1\n0\n");
    std::ostringstream output;
    runConsole(system, input, output);

    const std::string messages = output.str();
    const std::size_t nameError = messages.find("Ошибка: Имя исполнителя:");
    const std::size_t countPrompt = messages.find("Количество категорий (1-3): ");
    ASSERT_NE(nameError, std::string::npos);
    ASSERT_NE(countPrompt, std::string::npos);
    EXPECT_LT(nameError, countPrompt); // Число категорий спрашиваем только при непустом имени.
    EXPECT_NE(messages.find("Специализации не должны повторяться"), std::string::npos);
    EXPECT_EQ(messages.find("Неизвестная категория"), std::string::npos); // Ноль остался командой выхода, а не третьей категорией.
    EXPECT_TRUE(system.getUsers().empty());
}

TEST(ConsoleTest, EmptyUserListShowsHintAndStillPromptsForAuthor) // Показываем подсказку и оставляем ввод номера.
{
    SupportSystem system;
    std::istringstream input("4\n99\n0\n");
    std::ostringstream output;
    runConsole(system, input, output);

    const std::string messages = output.str();
    const std::size_t hint = messages.find("Подсказка: пользователей пока нет.");
    const std::size_t prompt = messages.find("Номер автора: ");
    ASSERT_NE(hint, std::string::npos);
    ASSERT_NE(prompt, std::string::npos);
    EXPECT_LT(hint, prompt); // Видим подсказку до запроса номера.
    EXPECT_NE(messages.find("Автор с номером 99 не найден"), std::string::npos);
}

TEST(ConsoleTest, NoMatchingAgentShowsHintAndStillPromptsForAssignee) // Проверяем подсказку по категории заявки.
{
    SupportSystem system;
    const int author = system.addUser("Анна");
    system.addAgent("Иван", {Category::Account});
    const int ticket = system.registerTicket(author, "Принтер", "Не печатает", Category::Technical);
    std::istringstream input("8\n1\n2\n0\n");
    std::ostringstream output;
    runConsole(system, input, output);

    const std::string messages = output.str();
    const std::size_t hint = messages.find("Подсказка: для категории «Техническая» пока нет подходящих исполнителей.");
    const std::size_t prompt = messages.find("Номер исполнителя: ");
    ASSERT_NE(hint, std::string::npos);
    ASSERT_NE(prompt, std::string::npos);
    EXPECT_LT(hint, prompt); // Подсказка не отменяет запрос номера.
    EXPECT_NE(messages.find("Пользователь не поддерживает категорию заявки"), std::string::npos);
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), 0);
}

TEST(ConsoleTest, ReopensClosedTicketFromMenu) // Проверяем повторное открытие через команду 12.
{
    SupportSystem system;
    const int author = system.addUser("Иван");
    const int agent = system.addAgent("Анна", {Category::Technical});
    const int ticket = system.registerTicket(author, "Принтер", "Не печатает", Category::Technical);
    system.assignTicket(ticket, agent);
    system.startTicket(ticket);
    system.closeTicket(ticket);

    std::istringstream input("12\n1\n6\n1\n0\n"); // Открываем закрытую заявку и смотрим её карточку.
    std::ostringstream output;
    runConsole(system, input, output);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::Assigned);
    EXPECT_NE(output.str().find("Исполнитель: Анна (#2)"), std::string::npos);
}

#include <gtest/gtest.h>

#include "SupportAgent.h"
#include "Ticket.h"
#include "Types.h"
#include "User.h"

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

TEST(DomainTypes, ConvertsKnownCodesAndRejectsUnknownEnums) // Проверяем числовые коды категорий и статусов.
{
    EXPECT_EQ(categoryFromInt(1), Category::Technical);
    EXPECT_EQ(categoryFromInt(2), Category::Account);
    EXPECT_EQ(categoryFromInt(3), Category::Other);
    EXPECT_EQ(statusFromInt(0), Status::New);
    EXPECT_EQ(statusFromInt(1), Status::Assigned);
    EXPECT_EQ(statusFromInt(2), Status::InProgress);
    EXPECT_EQ(statusFromInt(3), Status::Closed);

    for (int code = -2; code <= 5; ++code) // Перебираем допустимые коды и значения за их пределами.
    {
        if (code >= 1 && code <= 3)
        {
            EXPECT_TRUE(isValidCategory(static_cast<Category>(code)));
            EXPECT_FALSE(categoryName(static_cast<Category>(code)).empty());
        }
        else // Коды за пределами списка категорий отклоняем.
        {
            EXPECT_FALSE(isValidCategory(static_cast<Category>(code)));
            EXPECT_THROW(categoryFromInt(code), std::invalid_argument);
            EXPECT_THROW(categoryName(static_cast<Category>(code)), std::invalid_argument);
        }
        if (code >= 0 && code <= 3)
        {
            EXPECT_TRUE(isValidStatus(static_cast<Status>(code)));
            EXPECT_FALSE(statusName(static_cast<Status>(code)).empty());
        }
        else // Коды за пределами списка статусов отклоняем.
        {
            EXPECT_FALSE(isValidStatus(static_cast<Status>(code)));
            EXPECT_THROW(statusFromInt(code), std::invalid_argument);
            EXPECT_THROW(statusName(static_cast<Status>(code)), std::invalid_argument);
        }
    }
}

TEST(DomainText, RejectsEmptyMultilineAndEmbeddedNullFields) // Проверяем пустой текст, переводы строки и нулевой байт.
{
    const std::vector<std::string> invalidTexts =
    {
        "", " \t\v\f ", "строка\nдругая", "строка\rдругая", std::string("ab\0cd", 5)
    };
    for (const std::string& text : invalidTexts) // Передаём одинаковые неверные строки во все текстовые поля.
    {
        EXPECT_THROW(validateText(text, "Поле"), std::invalid_argument);
        EXPECT_THROW(User(1, text), std::invalid_argument);
        EXPECT_THROW(SupportAgent(1, text, {Category::Technical}), std::invalid_argument);
        EXPECT_THROW(Ticket(1, 2, text, "Описание", Category::Technical), std::invalid_argument);
        EXPECT_THROW(Ticket(1, 2, "Тема", text, Category::Technical), std::invalid_argument);
    }
    EXPECT_NO_THROW(validateText("  Иван Петров \t", "Имя"));
}

TEST(DomainUser, PolymorphismChoosesSpecializationsAndWritesRecordTypes) // Сравниваем пользователя и исполнителя через общий тип User.
{
    const User requester(7, "Анна Петрова");
    const std::unique_ptr<User> agent = std::make_unique<SupportAgent>(
        8, "Иван Сидоров", std::vector<Category>{Category::Account, Category::Technical});
    EXPECT_FALSE(requester.canHandle(Category::Technical));
    EXPECT_FALSE(requester.canHandle(static_cast<Category>(99)));
    EXPECT_TRUE(agent->canHandle(Category::Technical));
    EXPECT_TRUE(agent->canHandle(Category::Account));
    EXPECT_FALSE(agent->canHandle(Category::Other)); // У исполнителя нет этой специализации.
    EXPECT_FALSE(agent->canHandle(static_cast<Category>(99)));

    std::ostringstream serialized;
    requester.writeTo(serialized);
    agent->writeTo(serialized); // Вызов через базовый класс сохраняет тип исполнителя.
    EXPECT_EQ(serialized.str(), "USER\n7\nАнна Петрова\nAGENT\n8\nИван Сидоров\n2\n2\n1\n");
}

TEST(DomainUser, RejectsInvalidIdentityAndSpecializationLists) // Отклоняем неверные номера и списки специализаций.
{
    EXPECT_THROW(User(0, "Имя"), std::invalid_argument);
    EXPECT_THROW(User(-1, "Имя"), std::invalid_argument);
    EXPECT_THROW(SupportAgent(0, "Имя", {Category::Technical}), std::invalid_argument);
    EXPECT_THROW(SupportAgent(1, "Имя", {}), std::invalid_argument);
    EXPECT_THROW(SupportAgent(1, "Имя", {Category::Other, Category::Other}), std::invalid_argument);
    EXPECT_THROW(SupportAgent(1, "Имя", {static_cast<Category>(0)}), std::invalid_argument);
    EXPECT_THROW(SupportAgent(1, "Имя", {static_cast<Category>(4)}), std::invalid_argument);

    const SupportAgent agent(1, "Имя", {Category::Other, Category::Technical, Category::Account});
    EXPECT_EQ(agent.getSpecializations(),
        (std::vector<Category>{Category::Other, Category::Technical, Category::Account}));
}

TEST(DomainTicket, FollowsAssignmentReassignmentAndCompletionLifecycle) // Проходим весь путь заявки от создания до закрытия.
{
    Ticket ticket(1, 2, "  Не работает вход  ", "Ошибка при вводе пароля", Category::Technical);
    EXPECT_EQ(ticket.getStatus(), Status::New);
    EXPECT_EQ(ticket.getAssigneeId(), 0);
    ticket.classify(Category::Account);
    ticket.assign(5);
    ticket.assign(6); // Переназначаем ещё не начатую заявку.
    EXPECT_EQ(ticket.getStatus(), Status::Assigned);
    EXPECT_EQ(ticket.getAssigneeId(), 6);
    ticket.classify(Category::Other);
    ticket.unassign(); // Возвращаем заявку в очередь новых.
    EXPECT_EQ(ticket.getStatus(), Status::New);
    EXPECT_EQ(ticket.getAssigneeId(), 0);
    ticket.assign(7);
    ticket.start(); // Переходим к выполнению после назначения.
    EXPECT_EQ(ticket.getStatus(), Status::InProgress);
    ticket.close();
    EXPECT_EQ(ticket.getStatus(), Status::Closed);
    EXPECT_EQ(ticket.getAssigneeId(), 7);
    EXPECT_EQ(ticket.getCategory(), Category::Other);
    EXPECT_EQ(ticket.getId(), 1); // Проверяем, что работа над заявкой не изменила её номер и текст.
    EXPECT_EQ(ticket.getRequesterId(), 2);
    EXPECT_EQ(ticket.getTitle(), "  Не работает вход  ");
    EXPECT_EQ(ticket.getDescription(), "Ошибка при вводе пароля");
}

TEST(DomainTicket, RejectsInvalidConstructionAndRestoredState) // Проверяем поля при создании и восстановлении заявки.
{
    EXPECT_THROW(Ticket(0, 2, "Тема", "Описание", Category::Technical), std::invalid_argument);
    EXPECT_THROW(Ticket(-1, 2, "Тема", "Описание", Category::Technical), std::invalid_argument);
    EXPECT_THROW(Ticket(1, 0, "Тема", "Описание", Category::Technical), std::invalid_argument);
    EXPECT_THROW(Ticket(1, -2, "Тема", "Описание", Category::Technical), std::invalid_argument);
    EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", static_cast<Category>(0)), std::invalid_argument);
    EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", static_cast<Category>(4)), std::invalid_argument);
    EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", Category::Other, static_cast<Status>(-1)), std::invalid_argument);
    EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", Category::Other, static_cast<Status>(4)), std::invalid_argument);

    for (int code = 0; code <= 3; ++code) // Проверяем требование к исполнителю для каждого статуса.
    {
        const Status status = static_cast<Status>(code);
        EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", Category::Other, status, -1), std::invalid_argument);
        if (status == Status::New) // Проверяем отдельное правило для новой заявки без исполнителя.
        {
            EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", Category::Other, status, 3), std::invalid_argument);
        }
        else // Во всех остальных статусах нужен исполнитель.
        {
            EXPECT_THROW(Ticket(1, 2, "Тема", "Описание", Category::Other, status, 0), std::invalid_argument);
            const Ticket restored(1, 2, "Тема", "Описание", Category::Other, status, 3);
            EXPECT_EQ(restored.getStatus(), status);
            EXPECT_EQ(restored.getAssigneeId(), 3);
        }
    }
}

TEST(DomainTicket, InvalidInputPreservesNewAndAssignedState) // Неверные аргументы не должны менять заявку.
{
    for (int code = 0; code <= 1; ++code) // Пробуем неверные изменения для новой и назначенной заявки.
    {
        const Status status = static_cast<Status>(code);
        const int assignee = code == 0 ? 0 : 8;
        Ticket ticket(1, 2, "Тема", "Описание", Category::Technical, status, assignee);
        EXPECT_THROW(ticket.classify(static_cast<Category>(0)), std::invalid_argument);
        EXPECT_THROW(ticket.classify(static_cast<Category>(4)), std::invalid_argument);
        EXPECT_THROW(ticket.assign(0), std::invalid_argument);
        EXPECT_THROW(ticket.assign(-2), std::invalid_argument);
        EXPECT_EQ(ticket.getStatus(), status);
        EXPECT_EQ(ticket.getAssigneeId(), assignee);
        EXPECT_EQ(ticket.getCategory(), Category::Technical);
    }
}

TEST(DomainTicket, NewTicketRejectsPrematureLifecycleOperationsWithoutChanges) // Новую заявку нельзя начать или закрыть без назначения.
{
    Ticket ticket(1, 2, "Тема", "Описание", Category::Technical);
    EXPECT_THROW(ticket.unassign(), std::logic_error);
    EXPECT_THROW(ticket.start(), std::logic_error);
    EXPECT_THROW(ticket.close(), std::logic_error);
    EXPECT_EQ(ticket.getStatus(), Status::New);
    EXPECT_EQ(ticket.getAssigneeId(), 0);
}

TEST(DomainTicket, AssignedTicketCannotCloseWithoutStarting) // Сначала нужно начать выполнение назначенной заявки.
{
    Ticket ticket(1, 2, "Тема", "Описание", Category::Technical, Status::Assigned, 3);
    EXPECT_THROW(ticket.close(), std::logic_error);
    EXPECT_EQ(ticket.getStatus(), Status::Assigned);
    EXPECT_EQ(ticket.getAssigneeId(), 3);
}

TEST(DomainTicket, StartedAndClosedTicketsRejectEditingAndRepeatedStart) // После начала работы менять категорию или исполнителя нельзя.
{
    for (int code = 2; code <= 3; ++code) // Проверяем ограничения для заявок в работе и закрытых.
    {
        const Status status = static_cast<Status>(code);
        Ticket ticket(1, 2, "Тема", "Описание", Category::Technical, status, 3);
        EXPECT_THROW(ticket.classify(Category::Other), std::logic_error);
        EXPECT_THROW(ticket.assign(4), std::logic_error);
        EXPECT_THROW(ticket.unassign(), std::logic_error);
        EXPECT_THROW(ticket.start(), std::logic_error);
        if (status == Status::Closed) // Проверяем, что повторно закрыть заявку нельзя.
        {
            EXPECT_THROW(ticket.close(), std::logic_error);
        }
        EXPECT_EQ(ticket.getStatus(), status);
        EXPECT_EQ(ticket.getAssigneeId(), 3);
        EXPECT_EQ(ticket.getCategory(), Category::Technical);
    }
}

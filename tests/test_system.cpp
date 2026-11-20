#include <gtest/gtest.h>
#include "SupportSystem.h"
#include <stdexcept>

TEST(SupportSystem, AddsUsersAndTicketsWithIndependentSequentialIds) // Проверяем отдельные счётчики пользователей и заявок.
{
    SupportSystem system;
    EXPECT_TRUE(system.getUsers().empty());
    EXPECT_TRUE(system.getTickets().empty());
    const int requester = system.addUser("Анна Петрова");
    const int agent = system.addAgent("Иван Сидоров", {Category::Technical, Category::Other});
    EXPECT_EQ(requester, 1);
    EXPECT_EQ(agent, 2);
    EXPECT_EQ(system.registerTicket(requester, "Ошибка входа", "Не открывается приложение", Category::Technical), 1);
    EXPECT_EQ(system.registerTicket(agent, "Вопрос", "Как сменить адрес", Category::Other), 2); // Исполнитель тоже может подать заявку.
    EXPECT_EQ(system.getUser(requester).getName(), "Анна Петрова");
    EXPECT_TRUE(system.getUser(agent).canHandle(Category::Other));
    EXPECT_EQ(system.getTicket(1).getRequesterId(), requester);
    EXPECT_EQ(system.getTicket(1).getStatus(), Status::New);
    EXPECT_EQ(system.getTicket(1).getAssigneeId(), 0);
}

TEST(SupportSystem, FailedCreationDoesNotConsumeIdsOrAddRecords) // Ошибки создания не добавляют записи и не занимают номера.
{
    SupportSystem system;
    EXPECT_THROW(system.addUser(" \t"), std::invalid_argument);
    EXPECT_THROW(system.addAgent("Исполнитель", {}), std::invalid_argument);
    EXPECT_THROW(system.addAgent("Исполнитель", {static_cast<Category>(9)}), std::invalid_argument);
    const int requester = system.addUser("Анна");
    EXPECT_EQ(requester, 1);
    EXPECT_THROW(system.registerTicket(99, "Тема", "Описание", Category::Other), std::out_of_range);
    EXPECT_THROW(system.registerTicket(requester, "", "Описание", Category::Other), std::invalid_argument);
    EXPECT_THROW(system.registerTicket(requester, "Тема", "Описание", static_cast<Category>(9)), std::invalid_argument);
    EXPECT_TRUE(system.getTickets().empty());
    EXPECT_EQ(system.registerTicket(requester, "Тема", "Описание", Category::Other), 1);
    EXPECT_EQ(system.addAgent("Исполнитель", {Category::Other}), 2);
    EXPECT_EQ(system.getUsers().size(), 2U);
}

TEST(SupportSystem, UnknownIdsAreRejectedByEveryOperation) // Передаём неизвестные номера в операции системы.
{
    SupportSystem system;
    const int requester = system.addUser("Анна");
    const int ticket = system.registerTicket(requester, "Тема", "Описание", Category::Other);
    EXPECT_THROW(system.getUser(0), std::out_of_range);
    EXPECT_THROW(system.getTicket(-1), std::out_of_range);
    EXPECT_THROW(system.classifyTicket(99, Category::Other), std::out_of_range);
    EXPECT_THROW(system.assignTicket(99, requester), std::out_of_range);
    EXPECT_THROW(system.assignTicket(ticket, 99), std::out_of_range);
    EXPECT_THROW(system.unassignTicket(99), std::out_of_range);
    EXPECT_THROW(system.startTicket(99), std::out_of_range);
    EXPECT_THROW(system.closeTicket(99), std::out_of_range);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::New);
}

TEST(SupportSystem, AssignmentUsesVirtualSpecializationsAndSupportsReassignment) // Назначаем и переназначаем только по подходящей специализации.
{
    SupportSystem system;
    const int requester = system.addUser("Анна");
    const int technical = system.addAgent("Техник", {Category::Technical});
    const int account = system.addAgent("Учётные записи", {Category::Account});
    const int both = system.addAgent("Универсал", {Category::Technical, Category::Account});
    const int ticket = system.registerTicket(requester, "Тема", "Описание", Category::Technical);
    EXPECT_THROW(system.assignTicket(ticket, requester), std::invalid_argument); // Обычный пользователь не может выполнять заявки.
    EXPECT_THROW(system.assignTicket(ticket, account), std::invalid_argument); // У этого исполнителя другая специализация.
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::New);
    system.assignTicket(ticket, technical); // Сначала назначаем исполнителя с одной нужной категорией.
    EXPECT_THROW(system.assignTicket(ticket, account), std::invalid_argument); // У этого исполнителя другая специализация.
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), technical);
    system.assignTicket(ticket, both);
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), both);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::Assigned);
    system.unassignTicket(ticket);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::New);
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), 0);
}

TEST(SupportSystem, ClassificationPreservesAssignedCompatibilityOnRejection) // Отклоняем категорию, которую исполнитель не поддерживает.
{
    SupportSystem system;
    const int requester = system.addUser("Анна");
    const int agent = system.addAgent("Техник", {Category::Technical, Category::Other});
    const int ticket = system.registerTicket(requester, "Тема", "Описание", Category::Account);
    system.classifyTicket(ticket, Category::Technical);
    system.assignTicket(ticket, agent);
    EXPECT_THROW(system.classifyTicket(ticket, Category::Account), std::invalid_argument);
    EXPECT_THROW(system.classifyTicket(ticket, static_cast<Category>(99)), std::invalid_argument);
    EXPECT_EQ(system.getTicket(ticket).getCategory(), Category::Technical);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::Assigned);
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), agent);
    system.classifyTicket(ticket, Category::Other); // Исполнитель поддерживает и эту категорию.
    EXPECT_EQ(system.getTicket(ticket).getCategory(), Category::Other);
}

TEST(SupportSystem, LifecycleEnforcesStatusAndKeepsRejectedOperationsAtomic) // Проверяем переходы статусов и последствия отказов.
{
    SupportSystem system;
    const int requester = system.addUser("Анна");
    const int agent = system.addAgent("Техник", {Category::Technical});
    const int ticket = system.registerTicket(requester, "Тема", "Описание", Category::Technical);
    EXPECT_THROW(system.unassignTicket(ticket), std::logic_error);
    EXPECT_THROW(system.startTicket(ticket), std::logic_error);
    EXPECT_THROW(system.closeTicket(ticket), std::logic_error);
    EXPECT_THROW(system.reopenTicket(ticket), std::logic_error); // Новая заявка ещё ни разу не закрывалась.
    system.assignTicket(ticket, agent);
    EXPECT_THROW(system.closeTicket(ticket), std::logic_error);
    system.startTicket(ticket);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::InProgress);
    EXPECT_THROW(system.classifyTicket(ticket, Category::Technical), std::logic_error);
    EXPECT_THROW(system.assignTicket(ticket, agent), std::logic_error);
    EXPECT_THROW(system.unassignTicket(ticket), std::logic_error);
    EXPECT_THROW(system.startTicket(ticket), std::logic_error);
    EXPECT_THROW(system.reopenTicket(ticket), std::logic_error); // Работа уже идёт.
    system.closeTicket(ticket);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::Closed);
    EXPECT_THROW(system.closeTicket(ticket), std::logic_error);
    EXPECT_THROW(system.assignTicket(ticket, agent), std::logic_error);
    EXPECT_THROW(system.classifyTicket(ticket, Category::Technical), std::logic_error);
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), agent);
    EXPECT_EQ(system.getTicket(ticket).getCategory(), Category::Technical);
    system.reopenTicket(ticket); // Возвращаем закрытую заявку в статус «Назначена».
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::Assigned);
    EXPECT_EQ(system.getTicket(ticket).getAssigneeId(), agent); // Исполнитель остался прежним.
    EXPECT_THROW(system.reopenTicket(ticket), std::logic_error);
    system.startTicket(ticket);
    system.closeTicket(ticket);
    EXPECT_EQ(system.getTicket(ticket).getStatus(), Status::Closed);
}

#pragma once

#include "SupportSystem.h"
#include <QMainWindow>
#include <functional>

class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QWidget;

class MainWindow : public QMainWindow // Показываем данные SupportSystem и вызываем её операции из окна.
{
public:
    MainWindow();

private:
    SupportSystem system; // Храним одну модель для обеих вкладок.
    QTableWidget* tickets; // Виджеты принадлежат страницам Qt, здесь сохраняем указатели для обновления.
    QTableWidget* users;
    QPlainTextEdit* details;
    QPushButton* classifyButton;
    QPushButton* assignButton;
    QPushButton* unassignButton;
    QPushButton* startButton;
    QPushButton* closeButton;

    QWidget* createTicketsPage();
    QWidget* createUsersPage();
    void refreshTickets(int ticketId = 0); // После операции заново показываем заявки.
    void refreshUsers(); // Обновляем таблицу после добавления или загрузки.
    void updateTicketDetails(); // Показываем карточку и доступные действия.
    int selectedTicketId() const;
    void addUser(bool agent);
    void registerTicket();
    void classifyTicket();
    void assignTicket();
    void runTicketAction(const std::function<void(int)>& action);
    void saveFile();
    void openFile();
};

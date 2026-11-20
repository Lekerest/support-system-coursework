/** @file MainWindow.h
 *  @brief Оконный интерфейс системы поддержки.
 */
#pragma once

#include "SupportSystem.h"
#include <QMainWindow>
#include <QString>
#include <functional>

class QFileDialog;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QWidget;

/// @brief Показываем заявки и пользователей и передаём действия кнопок в SupportSystem.
class MainWindow : public QMainWindow
{
public:
    MainWindow(); ///< Создаём вкладки, таблицы и кнопки.

private:
    SupportSystem system; // Храним одну модель для обеих вкладок.
    QString fileDirectory; // Запоминаем папку последнего открытого или сохранённого файла.
    QTableWidget* tickets; // Виджеты принадлежат страницам Qt, здесь сохраняем указатели для обновления.
    QTableWidget* users;
    QPlainTextEdit* details;
    QPushButton* classifyButton;
    QPushButton* assignButton;
    QPushButton* unassignButton;
    QPushButton* startButton;
    QPushButton* closeOrReopenButton;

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
    QFileDialog* createFileDialog(const QString& title);
    void saveFile();
    void openFile();
    void saveToPath(const QString& path);
    void loadFromPath(const QString& path);
};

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
    SupportSystem system; ///< Храним одну модель для обеих вкладок.
    QString fileDirectory; ///< Запоминаем папку последнего открытого или сохранённого файла.
    QTableWidget* tickets; ///< Виджеты принадлежат страницам Qt, здесь сохраняем указатели для обновления.
    QTableWidget* users; ///< Таблица пользователей и исполнителей.
    QPlainTextEdit* details; ///< Карточка выбранной заявки.
    QPushButton* classifyButton; ///< Меняем категорию выбранной заявки.
    QPushButton* assignButton; ///< Открываем выбор исполнителя для заявки.
    QPushButton* unassignButton; ///< Снимаем назначение до начала работы.
    QPushButton* startButton; ///< Переводим назначенную заявку в работу.
    QPushButton* closeOrReopenButton; ///< Повторно используем одну кнопку для двух действий.

    QWidget* createTicketsPage(); ///< Создаём вкладку с заявками.
    QWidget* createUsersPage(); ///< Создаём вкладку с пользователями и исполнителями.
    void refreshTickets(int ticketId = 0); ///< После операции заново показываем заявки.
    void refreshUsers(); ///< Обновляем таблицу после добавления или загрузки.
    void updateTicketDetails(); ///< Показываем карточку и доступные действия.
    int selectedTicketId() const; ///< Возвращаем номер заявки или 0, если строка не выбрана.
    void addUser(bool agent); ///< Открываем форму с учётом выбранной роли.
    void registerTicket(); ///< Открываем форму новой заявки.
    void classifyTicket(); ///< Предлагаем выбрать категорию.
    void assignTicket(); ///< Предлагаем выбрать исполнителя.
    void runTicketAction(const std::function<void(int)>& action); ///< Применяем действие к выделенной заявке.
    QFileDialog* createFileDialog(const QString& title); ///< Настраиваем общие свойства файлового диалога.
    void saveFile(); ///< Просим выбрать путь для сохранения.
    void openFile(); ///< Просим выбрать сохранённый файл.
    void saveToPath(const QString& path); ///< Передаём выбранный путь в модель для записи.
    void loadFromPath(const QString& path); ///< Загружаем данные по выбранному пути.
};

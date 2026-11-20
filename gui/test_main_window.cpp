#include <gtest/gtest.h>

#include "MainWindow.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>

namespace
{
void fillDialog(MainWindow& window, const char* buttonName, const std::function<void(QDialog&)>& fill)
{
    QPushButton* button = window.findChild<QPushButton*>(QString::fromUtf8(buttonName));
    ASSERT_NE(button, nullptr);
    ASSERT_TRUE(button->isEnabled());
    QTimer::singleShot(0, &window, [fill]
    {
        QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        ASSERT_NE(dialog, nullptr);
        fill(*dialog);
        if (dialog->isVisible())
        {
            dialog->reject(); // Закрываем форму, если проверка внутри неё не прошла.
        }
    });
    button->click();
}

void enterText(QDialog& dialog, const char* field, const char* text)
{
    QLineEdit* edit = dialog.findChild<QLineEdit*>(QString::fromUtf8(field));
    ASSERT_NE(edit, nullptr);
    edit->setText(QString::fromUtf8(text));
}

void acceptDialog(QDialog& dialog)
{
    QDialogButtonBox* buttons = dialog.findChild<QDialogButtonBox*>();
    ASSERT_NE(buttons, nullptr);
    ASSERT_NE(buttons->button(QDialogButtonBox::Ok), nullptr);
    buttons->button(QDialogButtonBox::Ok)->click();
}
}

TEST(MainWindowTest, RegistersAssignsAndClosesTicket) // Проверяем основной сценарий через кнопки и формы окна.
{
    MainWindow window;
    window.show();
    QTabWidget* tabs = window.findChild<QTabWidget*>();
    ASSERT_NE(tabs, nullptr);
    tabs->setCurrentIndex(1); // Открываем список пользователей.

    fillDialog(window, "addUser", [](QDialog& dialog)
    {
        enterText(dialog, "name", "Иван Петров");
        acceptDialog(dialog);
    });
    fillDialog(window, "addAgent", [](QDialog& dialog)
    {
        enterText(dialog, "name", "Анна Соколова");
        QCheckBox* technical = dialog.findChild<QCheckBox*>("technical");
        ASSERT_NE(technical, nullptr);
        technical->setChecked(true);
        acceptDialog(dialog);
    });
    QTableWidget* users = window.findChild<QTableWidget*>("users");
    ASSERT_NE(users, nullptr);
    ASSERT_EQ(users->rowCount(), 2);

    tabs->setCurrentIndex(0); // Переходим к заявкам.
    fillDialog(window, "newTicket", [](QDialog& dialog)
    {
        enterText(dialog, "title", "Не работает принтер");
        enterText(dialog, "description", "Не печатает документы");
        acceptDialog(dialog);
    });
    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(tickets, nullptr);
    ASSERT_EQ(tickets->rowCount(), 1);
    EXPECT_EQ(tickets->item(0, 1)->text(), QString::fromUtf8("Не работает принтер"));
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Новая"));

    fillDialog(window, "assign", [](QDialog& dialog)
    {
        acceptDialog(dialog);
    });
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Назначена"));
    EXPECT_EQ(tickets->item(0, 4)->text(), QString::fromUtf8("Анна Соколова"));
    QPushButton* start = window.findChild<QPushButton*>("start");
    QPushButton* close = window.findChild<QPushButton*>("closeTicket");
    ASSERT_NE(start, nullptr);
    ASSERT_NE(close, nullptr);
    EXPECT_FALSE(close->isEnabled());
    start->click();
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("В работе"));
    close->click();
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Закрыта"));
    EXPECT_FALSE(start->isEnabled());
}

TEST(MainWindowTest, OpensAndSavesTheSameFormatAsConsole) // Открываем файл V1, меняем заявку и читаем результат через SupportSystem.
{
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString inputPath = directory.filePath("исходные заявки.txt");
    const QString outputPath = directory.filePath("новые заявки.txt");
    SupportSystem original;
    const int author = original.addUser("Иван");
    const int agent = original.addAgent("Анна", {Category::Technical, Category::Account});
    const int id = original.registerTicket(author, "Принтер", "Не печатает", Category::Technical);
    original.assignTicket(id, agent);
    original.saveToFile(QFile::encodeName(inputPath).toStdString());

    MainWindow window;
    window.show();
    fillDialog(window, "openFile", [&inputPath](QDialog& dialog)
    {
        QFileDialog* file = qobject_cast<QFileDialog*>(&dialog);
        ASSERT_NE(file, nullptr);
        file->selectFile(inputPath);
        dialog.accept();
    });
    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(tickets, nullptr);
    ASSERT_EQ(tickets->rowCount(), 1);
    EXPECT_EQ(tickets->item(0, 4)->text(), QString::fromUtf8("Анна"));

    fillDialog(window, "classify", [](QDialog& dialog)
    {
        QComboBox* category = dialog.findChild<QComboBox*>();
        ASSERT_NE(category, nullptr);
        category->setCurrentIndex(category->findData(static_cast<int>(Category::Account)));
        acceptDialog(dialog);
    });
    EXPECT_EQ(tickets->item(0, 2)->text(), QString::fromUtf8("Учётная запись"));

    QPushButton* unassign = window.findChild<QPushButton*>("unassign");
    ASSERT_NE(unassign, nullptr);
    unassign->click();
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Новая"));

    fillDialog(window, "saveFile", [&outputPath](QDialog& dialog)
    {
        QFileDialog* file = qobject_cast<QFileDialog*>(&dialog);
        ASSERT_NE(file, nullptr);
        file->selectFile(outputPath);
        dialog.accept();
    });
    SupportSystem saved;
    ASSERT_NO_THROW(saved.loadFromFile(QFile::encodeName(outputPath).toStdString()));
    EXPECT_EQ(saved.getTicket(id).getCategory(), Category::Account);
    EXPECT_EQ(saved.getTicket(id).getAssigneeId(), 0);
}

int main(int argc, char* argv[])
{
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs); // В тесте управляем файловыми формами через Qt.
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

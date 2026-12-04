#include <gtest/gtest.h>

#include "MainWindow.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>

namespace // Вспомогательные функции для работы тестов с окном.
{
void fillDialog(MainWindow& window, const char* buttonName, const std::function<void(QDialog&)>& fill) // Открываем форму кнопкой и передаём её в сценарий теста.
{
    QPushButton* button = window.findChild<QPushButton*>(QString::fromUtf8(buttonName));
    ASSERT_NE(button, nullptr);
    ASSERT_TRUE(button->isEnabled());
    QTimer timer; // Таймер работает только пока тест нажимает кнопку и ждёт форму.
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, &window, [fill]
    {
        QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        ASSERT_NE(dialog, nullptr);
        fill(*dialog);
        if (dialog->isVisible())
        {
            dialog->reject(); // Закрываем форму, если проверка внутри неё не прошла.
        }
    });
    timer.start(0); // Заполняем форму после её открытия в цикле событий Qt.
    button->click();
    EXPECT_FALSE(timer.isActive()); // Нажатие должно было открыть модальное окно.
}

void enterText(QDialog& dialog, const char* field, const char* text) // Ищем поле формы по имени и вводим текст.
{
    QLineEdit* edit = dialog.findChild<QLineEdit*>(QString::fromUtf8(field));
    ASSERT_NE(edit, nullptr);
    edit->setText(QString::fromUtf8(text));
}

void acceptDialog(QDialog& dialog) // Подтверждаем форму той же кнопкой, что и пользователь.
{
    QDialogButtonBox* buttons = dialog.findChild<QDialogButtonBox*>();
    ASSERT_NE(buttons, nullptr);
    ASSERT_NE(buttons->button(QDialogButtonBox::Ok), nullptr);
    buttons->button(QDialogButtonBox::Ok)->click();
}

void enterPath(QFileDialog& file, const QString& path) // Вводим путь в файловом диалоге.
{
    const QFileInfo entry(path);
    file.setDirectory(entry.absolutePath());
    QLineEdit* name = file.findChild<QLineEdit*>("fileNameEdit");
    ASSERT_NE(name, nullptr);
    name->setText(entry.fileName()); // Вводим имя в поле, как при ручном выборе файла.
    ASSERT_FALSE(file.selectedFiles().empty());
    const QFileInfo selected(file.selectedFiles().front());
    EXPECT_EQ(selected.fileName(), entry.fileName());
    EXPECT_EQ(selected.absoluteDir().canonicalPath(), entry.absoluteDir().canonicalPath());
}

void selectPath(QFileDialog& file, const QString& path) // Выбираем путь и проверяем подтверждение.
{
    ASSERT_NO_FATAL_FAILURE(enterPath(file, path));
    QDialog& dialog = file; // Вызываем виртуальное подтверждение через публичный метод QDialog.
    bool accepted = false;
    const QMetaObject::Connection connection = QObject::connect(&file, &QDialog::accepted, [&accepted] { accepted = true; });
    dialog.accept();
    QApplication::processEvents(); // Даём Qt завершить обработку подтверждения.
    QObject::disconnect(connection);
    EXPECT_TRUE(accepted);
}

void addAuthor(MainWindow& window, const char* name) // Добавляем автора через вкладку пользователей.
{
    QTabWidget* tabs = window.findChild<QTabWidget*>();
    ASSERT_NE(tabs, nullptr);
    tabs->setCurrentIndex(1);
    fillDialog(window, "addUser", [name](QDialog& dialog)
    {
        enterText(dialog, "name", name);
        acceptDialog(dialog);
    });
    tabs->setCurrentIndex(0); // Возвращаемся к заявкам.
}

void answerMessage(QDialog& dialog, const char* text, QMessageBox::StandardButton answer) // Проверяем сообщение и нажимаем нужную кнопку.
{
    QMessageBox* message = qobject_cast<QMessageBox*>(&dialog);
    ASSERT_NE(message, nullptr);
    EXPECT_TRUE(message->text().contains(QString::fromUtf8(text)));
    ASSERT_NE(message->button(answer), nullptr);
    message->button(answer)->click();
}
}

TEST(MainWindowTest, RegistersAssignsClosesAndReopensTicket) // Проверяем сценарий через кнопки, таблицу и карточку.
{
    MainWindow window;
    window.show();
    QTabWidget* tabs = window.findChild<QTabWidget*>();
    ASSERT_NE(tabs, nullptr);
    tabs->setCurrentIndex(1); // Открываем список пользователей.

    fillDialog(window, "addUser", [](QDialog& dialog) // Проверяем, что обычный пользователь добавляется без выбора категорий.
    {
        EXPECT_TRUE(dialog.findChildren<QCheckBox*>().empty()); // В форме пользователя показываем только имя.
        enterText(dialog, "name", "Иван Петров");
        acceptDialog(dialog);
    });
    fillDialog(window, "addAgent", [](QDialog& dialog) // Добавляем исполнителя с технической специализацией.
    {
        enterText(dialog, "name", "Анна Соколова");
        QCheckBox* technical = dialog.findChild<QCheckBox*>("technical");
        ASSERT_NE(technical, nullptr);
        EXPECT_TRUE(technical->isVisible());
        technical->setChecked(true);
        acceptDialog(dialog);
    });
    QTableWidget* users = window.findChild<QTableWidget*>("users");
    ASSERT_NE(users, nullptr);
    ASSERT_EQ(users->rowCount(), 2);

    tabs->setCurrentIndex(0); // Переходим к заявкам.
    fillDialog(window, "newTicket", [](QDialog& dialog) // Создаём заявку через ту же форму, что видит пользователь.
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
    QPlainTextEdit* details = window.findChild<QPlainTextEdit*>();
    ASSERT_NE(details, nullptr);
    EXPECT_TRUE(details->toPlainText().contains("Статус: Новая"));
    EXPECT_TRUE(details->toPlainText().contains("Исполнитель: не назначен"));

    fillDialog(window, "assign", [](QDialog& dialog) // Подтверждаем единственного подходящего исполнителя.
    {
        acceptDialog(dialog);
    });
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Назначена"));
    EXPECT_EQ(tickets->item(0, 4)->text(), QString::fromUtf8("Анна Соколова"));
    EXPECT_TRUE(details->toPlainText().contains("Исполнитель: Анна Соколова"));
    QPushButton* start = window.findChild<QPushButton*>("start");
    QPushButton* close = window.findChild<QPushButton*>("closeTicket");
    ASSERT_NE(start, nullptr);
    ASSERT_NE(close, nullptr);
    EXPECT_FALSE(close->isEnabled());
    start->click(); // Проверяем переход в работу перед закрытием.
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("В работе"));
    close->click();
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Закрыта"));
    EXPECT_TRUE(details->toPlainText().contains("Статус: Закрыта"));
    EXPECT_FALSE(start->isEnabled());
    EXPECT_EQ(close->text(), QString::fromUtf8("Открыть снова"));
    ASSERT_TRUE(close->isEnabled());
    close->click();
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Назначена"));
    EXPECT_TRUE(details->toPlainText().contains("Статус: Назначена"));
    EXPECT_TRUE(details->toPlainText().contains("Исполнитель: Анна Соколова"));
    EXPECT_TRUE(start->isEnabled()); // После повторного открытия работу можно начать снова.
    EXPECT_FALSE(close->isEnabled());
}

TEST(MainWindowTest, OpensAndSavesTheSameFormatAsConsole) // Открываем файл V1, меняем заявку и читаем результат через SupportSystem.
{
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString inputPath = directory.filePath("исходные заявки");
    const QString outputPath = directory.filePath("новые заявки.txt");
    SupportSystem original;
    const int author = original.addUser("Иван");
    const int agent = original.addAgent("Анна", {Category::Technical, Category::Account});
    const int id = original.registerTicket(author, "Принтер", "Не печатает", Category::Technical);
    original.assignTicket(id, agent);
    original.startTicket(id);
    original.closeTicket(id);
    original.saveToFile(QFile::encodeName(inputPath).toStdString()); // Готовим файл V1 без расширения через модель.

    MainWindow window;
    window.show();
    QPushButton* open = window.findChild<QPushButton*>("openFile");
    ASSERT_NE(open, nullptr);
    open->click();
    QFileDialog* importDialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
    ASSERT_NE(importDialog, nullptr); // Нажатие вернуло управление, а окно выбора осталось открытым.
    ASSERT_TRUE(importDialog->isVisible());
    EXPECT_TRUE(importDialog->testOption(QFileDialog::DontUseNativeDialog));
    EXPECT_EQ(importDialog->selectedNameFilter(), QString::fromUtf8("Все файлы (*)"));
    selectPath(*importDialog, inputPath);

    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(tickets, nullptr);
    ASSERT_EQ(tickets->rowCount(), 1);
    EXPECT_EQ(tickets->item(0, 4)->text(), QString::fromUtf8("Анна"));
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Закрыта"));
    QPushButton* reopen = window.findChild<QPushButton*>("closeTicket");
    ASSERT_NE(reopen, nullptr);
    ASSERT_TRUE(reopen->isEnabled());
    reopen->click(); // Ранее сохранённую закрытую заявку тоже можно открыть.
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Назначена"));

    fillDialog(window, "classify", [](QDialog& dialog) // Меняем категорию на другую специализацию того же исполнителя.
    {
        QComboBox* category = dialog.findChild<QComboBox*>();
        ASSERT_NE(category, nullptr);
        category->setCurrentIndex(category->findData(static_cast<int>(Category::Account)));
        acceptDialog(dialog);
    });
    EXPECT_EQ(tickets->item(0, 2)->text(), QString::fromUtf8("Учётная запись"));

    QPushButton* unassign = window.findChild<QPushButton*>("unassign");
    ASSERT_NE(unassign, nullptr);
    unassign->click(); // Проверяем возвращение в очередь новых.
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Новая"));

    QPushButton* save = window.findChild<QPushButton*>("saveFile");
    ASSERT_NE(save, nullptr);
    save->click();
    QFileDialog* saveDialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
    ASSERT_NE(saveDialog, nullptr);
    ASSERT_TRUE(saveDialog->isVisible());
    EXPECT_TRUE(saveDialog->testOption(QFileDialog::DontUseNativeDialog));
    EXPECT_EQ(saveDialog->directory().canonicalPath(), QFileInfo(outputPath).absoluteDir().canonicalPath());
    selectPath(*saveDialog, outputPath);
    SupportSystem saved; // Проверяем файл, записанный из окна, через общую модель.
    ASSERT_NO_THROW(saved.loadFromFile(QFile::encodeName(outputPath).toStdString()));
    EXPECT_EQ(saved.getTicket(id).getCategory(), Category::Account);
    EXPECT_EQ(saved.getTicket(id).getAssigneeId(), 0);
    EXPECT_TRUE(window.statusBar()->currentMessage().contains(QFileInfo(outputPath).fileName())); // Видно, куда записали данные.
}

TEST(MainWindowTest, RequiresAuthorBeforeCreatingTicket) // Без пользователей окно подсказывает, как добавить автора.
{
    MainWindow window;
    window.show();
    fillDialog(window, "newTicket", [](QDialog& dialog)
    {
        answerMessage(dialog, "Добавьте пользователя", QMessageBox::Ok);
    });

    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(tickets, nullptr);
    EXPECT_EQ(tickets->rowCount(), 0);
}

TEST(MainWindowTest, CancelsTicketCreation) // Отмена заполненной формы оставляет список заявок пустым.
{
    MainWindow window;
    window.show();
    ASSERT_NO_FATAL_FAILURE(addAuthor(window, "Иван"));
    fillDialog(window, "newTicket", [](QDialog& dialog)
    {
        enterText(dialog, "title", "Не работает принтер");
        enterText(dialog, "description", "Не печатает документы");
        QDialogButtonBox* buttons = dialog.findChild<QDialogButtonBox*>();
        ASSERT_NE(buttons, nullptr);
        ASSERT_NE(buttons->button(QDialogButtonBox::Cancel), nullptr);
        buttons->button(QDialogButtonBox::Cancel)->click();
    });

    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(tickets, nullptr);
    EXPECT_EQ(tickets->rowCount(), 0);
}

TEST(MainWindowTest, ShowsMessageWhenNoAgentMatches) // Без подходящего исполнителя заявка остаётся новой.
{
    MainWindow window;
    window.show();
    ASSERT_NO_FATAL_FAILURE(addAuthor(window, "Иван"));
    fillDialog(window, "newTicket", [](QDialog& dialog)
    {
        enterText(dialog, "title", "Не работает принтер");
        enterText(dialog, "description", "Не печатает документы");
        acceptDialog(dialog);
    });

    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(tickets, nullptr);
    ASSERT_EQ(tickets->rowCount(), 1);
    fillDialog(window, "assign", [](QDialog& dialog)
    {
        answerMessage(dialog, "Добавьте исполнителя с нужной специализацией", QMessageBox::Ok);
    });
    EXPECT_EQ(tickets->item(0, 3)->text(), QString::fromUtf8("Новая"));
}

TEST(MainWindowTest, AsksBeforeReplacingExistingData) // При отказе сохраняем текущие данные, при согласии загружаем файл.
{
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath("другие заявки.txt");
    SupportSystem imported;
    const int author = imported.addUser("Анна");
    imported.registerTicket(author, "Доступ к почте", "Не получается войти", Category::Account);
    imported.saveToFile(QFile::encodeName(path).toStdString());

    MainWindow window;
    window.show();
    ASSERT_NO_FATAL_FAILURE(addAuthor(window, "Иван"));
    QPushButton* open = window.findChild<QPushButton*>("openFile");
    QTableWidget* users = window.findChild<QTableWidget*>("users");
    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets");
    ASSERT_NE(open, nullptr);
    ASSERT_NE(users, nullptr);
    ASSERT_NE(tickets, nullptr);

    const auto importFile = [&](QMessageBox::StandardButton answer)
    {
        open->click();
        QFileDialog* file = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
        ASSERT_NE(file, nullptr);
        ASSERT_NO_FATAL_FAILURE(enterPath(*file, path));
        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, &window, [answer] // Отвечаем на вопрос после выбора файла.
        {
            QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            ASSERT_NE(dialog, nullptr);
            answerMessage(*dialog, "Загрузка заменит текущие данные", answer);
            if (dialog->isVisible())
            {
                dialog->reject(); // Закрываем диалог при ошибке проверки.
            }
        });
        timer.start(0);
        QDialog& fileDialog = *file;
        fileDialog.accept(); // Подтверждаем выбор, чтобы открыть вопрос о замене.
        QApplication::processEvents();
        EXPECT_FALSE(timer.isActive());
    };

    ASSERT_NO_FATAL_FAILURE(importFile(QMessageBox::No));
    ASSERT_EQ(users->rowCount(), 1);
    EXPECT_EQ(users->item(0, 1)->text(), QString::fromUtf8("Иван"));
    EXPECT_EQ(tickets->rowCount(), 0);

    ASSERT_NO_FATAL_FAILURE(importFile(QMessageBox::Yes));
    ASSERT_EQ(users->rowCount(), 1);
    EXPECT_EQ(users->item(0, 1)->text(), QString::fromUtf8("Анна"));
    ASSERT_EQ(tickets->rowCount(), 1);
    EXPECT_EQ(tickets->item(0, 1)->text(), QString::fromUtf8("Доступ к почте"));
}

int main(int argc, char* argv[]) // Создаём приложение Qt перед запуском Google Test.
{
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

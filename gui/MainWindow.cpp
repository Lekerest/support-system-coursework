#include "MainWindow.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <exception>

namespace // Вспомогательные функции нужны только в этом файле.
{
const Category availableCategories[] = {Category::Technical, Category::Account, Category::Other}; // Один список категорий для таблиц и форм.

void setupTable(QTableWidget& table, const QStringList& headings, int stretchColumn) // Настраиваем таблицу для просмотра и выбора строк.
{
    table.setColumnCount(headings.size()); // Задаём колонки по переданным заголовкам.
    table.setHorizontalHeaderLabels(headings);
    table.setEditTriggers(QAbstractItemView::NoEditTriggers); // Запрещаем изменение данных прямо в таблице.
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setSelectionMode(QAbstractItemView::SingleSelection); // Позволяем выбрать одну строку.
    table.setAlternatingRowColors(true);
    table.verticalHeader()->hide();
    table.horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // Учитываем содержимое колонок, одну растягиваем на свободное место.
    table.horizontalHeader()->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
}

void addCategories(QComboBox& list) // Показываем название, а в значение пункта кладём код категории.
{
    for (Category category : availableCategories)
    {
        list.addItem(QString::fromStdString(categoryName(category)), static_cast<int>(category));
    }
}

void addDialogButtons(QDialog& dialog, QFormLayout& form, const std::function<void()>& apply) // Добавляем подтверждение и отмену для формы.
{
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText("Готово");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    form.addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject); // Отмена закрывает форму без применения.
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, apply] // По кнопке «Готово» выполняем переданное действие.
    {
        try
        {
            apply(); // Закрываем форму только после успешной операции.
            dialog.accept();
        }
        catch (const std::exception& error) // Показываем ошибку и оставляем форму открытой.
        {
            QMessageBox::warning(&dialog, "Проверьте данные", QString::fromUtf8(error.what()));
        }
    });
}
}

MainWindow::MainWindow() // Создаём главное окно и показываем пустую систему.
{
    setWindowTitle("Служба поддержки");
    resize(1000, 650);
    setMinimumSize(820, 510);

    fileDirectory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (fileDirectory.isEmpty() || !QDir(fileDirectory).exists())
    {
        fileDirectory = QDir::homePath(); // Начинаем в домашней папке, если папки документов нет.
    }

    QWidget* content = new QWidget(this); // Готовим общую область для файловых кнопок и вкладок.
    QVBoxLayout* layout = new QVBoxLayout(content);
    QHBoxLayout* files = new QHBoxLayout;
    QPushButton* open = new QPushButton("Открыть файл…", content);
    QPushButton* save = new QPushButton("Сохранить в файл…", content);
    open->setObjectName("openFile");
    save->setObjectName("saveFile");
    files->addWidget(open);
    files->addWidget(save);
    files->addStretch(); // Оставляем кнопки файлов слева.
    layout->addLayout(files);

    QTabWidget* tabs = new QTabWidget(content); // Разделяем заявки и пользователей по вкладкам.
    tabs->addTab(createTicketsPage(), "Заявки");
    tabs->addTab(createUsersPage(), "Пользователи");
    layout->addWidget(tabs);
    setCentralWidget(content);

    connect(open, &QPushButton::clicked, this, &MainWindow::openFile); // Связываем файловые кнопки с диалогами.
    connect(save, &QPushButton::clicked, this, &MainWindow::saveFile);
    refreshUsers();
    refreshTickets();
}

QWidget* MainWindow::createTicketsPage() // Собираем таблицу, карточку и кнопки заявки.
{
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    QHBoxLayout* createRow = new QHBoxLayout; // Размещаем кнопку новой заявки над таблицей.
    QPushButton* create = new QPushButton("Новая заявка…", page);
    create->setObjectName("newTicket");
    createRow->addWidget(create);
    createRow->addStretch();
    layout->addLayout(createRow);

    tickets = new QTableWidget(page); // Список заявок занимает свободное место на вкладке.
    tickets->setObjectName("tickets");
    setupTable(*tickets, {"№", "Тема", "Категория", "Статус", "Исполнитель"}, 1);
    layout->addWidget(tickets, 1);

    layout->addWidget(new QLabel("Карточка заявки", page)); // Под таблицей показываем данные выбранной заявки.
    details = new QPlainTextEdit(page);
    details->setReadOnly(true);
    details->setMaximumHeight(150); // Оставляем место для статуса, исполнителя и описания.
    details->setPlaceholderText("Выберите заявку в таблице.");
    layout->addWidget(details);

    QHBoxLayout* actions = new QHBoxLayout;
    classifyButton = new QPushButton("Сменить категорию…", page);
    assignButton = new QPushButton("Назначить…", page);
    unassignButton = new QPushButton("Снять назначение", page);
    startButton = new QPushButton("Начать работу", page);
    closeOrReopenButton = new QPushButton("Закрыть заявку", page);
    classifyButton->setObjectName("classify");
    assignButton->setObjectName("assign");
    unassignButton->setObjectName("unassign");
    startButton->setObjectName("start");
    closeOrReopenButton->setObjectName("closeTicket");
    actions->addWidget(classifyButton);
    actions->addWidget(assignButton);
    actions->addWidget(unassignButton);
    actions->addStretch(); // Отделяем кнопки этапов работы от кнопок назначения.
    actions->addWidget(startButton);
    actions->addWidget(closeOrReopenButton);
    layout->addLayout(actions);

    connect(tickets, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateTicketDetails); // При выборе другой строки обновляем карточку и кнопки.
    connect(create, &QPushButton::clicked, this, &MainWindow::registerTicket);
    connect(classifyButton, &QPushButton::clicked, this, &MainWindow::classifyTicket);
    connect(assignButton, &QPushButton::clicked, this, &MainWindow::assignTicket);
    connect(unassignButton, &QPushButton::clicked, this, [this]
    {
        runTicketAction([this](int id) { system.unassignTicket(id); });
    });
    connect(startButton, &QPushButton::clicked, this, [this]
    {
        runTicketAction([this](int id) { system.startTicket(id); });
    });
    connect(closeOrReopenButton, &QPushButton::clicked, this, [this] // Одна кнопка закрывает или открывает заявку по её статусу.
    {
        runTicketAction([this](int id)
        {
            if (system.getTicket(id).getStatus() == Status::Closed)
            {
                system.reopenTicket(id);
            }
            else
            {
                system.closeTicket(id);
            }
        });
    });
    return page;
}

QWidget* MainWindow::createUsersPage() // Собираем кнопки добавления и список пользователей.
{
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    QHBoxLayout* actions = new QHBoxLayout;
    QPushButton* user = new QPushButton("Добавить пользователя…", page);
    QPushButton* agent = new QPushButton("Добавить исполнителя…", page);
    user->setObjectName("addUser");
    agent->setObjectName("addAgent");
    actions->addWidget(user);
    actions->addWidget(agent);
    actions->addStretch(); // Отделяем кнопки этапов работы от кнопок назначения.
    layout->addLayout(actions);

    users = new QTableWidget(page); // Показываем номер, имя, роль и специализации.
    users->setObjectName("users");
    setupTable(*users, {"№", "Имя", "Роль", "Специализации"}, 1);
    layout->addWidget(users);
    connect(user, &QPushButton::clicked, this, [this] { addUser(false); }); // Открываем общую форму в режиме пользователя.
    connect(agent, &QPushButton::clicked, this, [this] { addUser(true); }); // Открываем ту же форму со специализациями.
    return page;
}

void MainWindow::refreshTickets(int ticketId) // Перечитываем заявки после операции и восстанавливаем выделение.
{
    {
        const QSignalBlocker block(tickets); // Ждём, пока таблица заполнится, прежде чем менять карточку.
        tickets->setRowCount(0);
        for (const Ticket& ticket : system.getTickets())
        {
            const int row = tickets->rowCount();
            tickets->insertRow(row);
            tickets->setItem(row, 0, new QTableWidgetItem(QString::number(ticket.getId())));
            tickets->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(ticket.getTitle())));
            tickets->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(categoryName(ticket.getCategory()))));
            tickets->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(statusName(ticket.getStatus()))));
            const QString assignee = ticket.getAssigneeId() == 0 ? QString("—")
                : QString::fromStdString(system.getUser(ticket.getAssigneeId()).getName());
            tickets->setItem(row, 4, new QTableWidgetItem(assignee));
            if (ticket.getId() == ticketId) // Восстанавливаем выделение по номеру заявки.
            {
                tickets->selectRow(row);
            }
        }
        if (tickets->currentRow() < 0 && tickets->rowCount() > 0) // Выбираем первую заявку, если прежняя строка не найдена.
        {
            tickets->selectRow(0);
        }
    }
    updateTicketDetails();
}

void MainWindow::refreshUsers() // Заново заполняем список пользователей из модели.
{
    users->setRowCount(0);
    for (const User* user : system.getUsers())
    {
        QStringList specializations;
        for (Category category : availableCategories)
        {
            if (user->canHandle(category)) // Роль исполнителя видна по его специализациям.
            {
                specializations.append(QString::fromStdString(categoryName(category)));
            }
        }
        const int row = users->rowCount(); // Добавляем строку после сбора специализаций.
        users->insertRow(row);
        users->setItem(row, 0, new QTableWidgetItem(QString::number(user->getId())));
        users->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(user->getName())));
        users->setItem(row, 2, new QTableWidgetItem(specializations.isEmpty() ? "Пользователь" : "Исполнитель"));
        users->setItem(row, 3, new QTableWidgetItem(specializations.join(", ")));
    }
}

int MainWindow::selectedTicketId() const // Читаем номер заявки из первой колонки выбранной строки.
{
    QTableWidgetItem* number = tickets->item(tickets->currentRow(), 0);
    return number == nullptr ? 0 : number->text().toInt(); // Ноль означает, что заявка не выбрана.
}

void MainWindow::updateTicketDetails() // Обновляем карточку и доступные кнопки.
{
    const int id = selectedTicketId();
    if (id == 0) // Без выбранной строки очищаем карточку и отключаем действия.
    {
        details->clear();
        classifyButton->setEnabled(false);
        assignButton->setEnabled(false);
        unassignButton->setEnabled(false);
        startButton->setEnabled(false);
        closeOrReopenButton->setText("Закрыть заявку");
        closeOrReopenButton->setEnabled(false);
        return;
    }
    const Ticket& ticket = system.getTicket(id);
    const Status status = ticket.getStatus();
    const int assigneeId = ticket.getAssigneeId();
    const QString assignee = assigneeId == 0 ? QString("не назначен")
        : QString::fromStdString(system.getUser(assigneeId).getName());
    details->setPlainText(QString("Автор: %1\nТема: %2\nСтатус: %3\nИсполнитель: %4\n\nОписание: %5")
        .arg(QString::fromStdString(system.getUser(ticket.getRequesterId()).getName()),
             QString::fromStdString(ticket.getTitle()), QString::fromStdString(statusName(status)),
             assignee, QString::fromStdString(ticket.getDescription())));
    classifyButton->setEnabled(ticket.isBeforeStart()); // Разрешаем действия по текущему статусу заявки.
    assignButton->setEnabled(ticket.isBeforeStart());
    unassignButton->setEnabled(status == Status::Assigned);
    startButton->setEnabled(status == Status::Assigned);
    closeOrReopenButton->setText(status == Status::Closed ? "Открыть снова" : "Закрыть заявку");
    closeOrReopenButton->setEnabled(status == Status::InProgress || status == Status::Closed);
}

void MainWindow::addUser(bool agent) // Открываем форму добавления пользователя или исполнителя.
{
    QDialog dialog(this);
    dialog.setWindowTitle(agent ? "Добавить исполнителя" : "Добавить пользователя");
    dialog.setMinimumWidth(360);
    QFormLayout form(&dialog);
    QLineEdit name(&dialog);
    name.setObjectName("name");
    form.addRow("Имя:", &name);
    QCheckBox technical("Техническая");
    QCheckBox account("Учётная запись");
    QCheckBox other("Другое");
    technical.setObjectName("technical");
    if (agent)
    {
        form.addRow("Специализации:", &technical); // Только здесь Qt добавляет флажки в диалог.
        form.addRow("", &account);
        form.addRow("", &other);
    }
    addDialogButtons(dialog, form, [&]
    {
        if (!agent)
        {
            system.addUser(name.text().toStdString());
            return;
        }
        std::vector<Category> categories; // Собираем отмеченные специализации перед добавлением исполнителя.
        if (technical.isChecked())
        {
            categories.push_back(Category::Technical);
        }
        if (account.isChecked())
        {
            categories.push_back(Category::Account);
        }
        if (other.isChecked())
        {
            categories.push_back(Category::Other);
        }
        system.addAgent(name.text().toStdString(), categories);
    });
    if (dialog.exec() == QDialog::Accepted)
    {
        refreshUsers(); // Выводим обновлённый список пользователей.
    }
}

void MainWindow::registerTicket() // Собираем данные новой заявки в диалоге.
{
    const std::vector<const User*> authors = system.getUsers();
    if (authors.empty()) // Подсказываем, где добавить первого автора.
    {
        QMessageBox::information(this, "Нет авторов", "Добавьте пользователя на вкладке «Пользователи».");
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Новая заявка");
    dialog.setMinimumWidth(430);
    QFormLayout form(&dialog);
    QComboBox author(&dialog);
    for (const User* user : authors) // Показываем имя и номер, сохраняем номер в данных пункта.
    {
        author.addItem(QString("%1 · %2").arg(user->getId()).arg(QString::fromStdString(user->getName())), user->getId());
    }
    QLineEdit title(&dialog);
    QLineEdit description(&dialog);
    QComboBox category(&dialog);
    title.setObjectName("title");
    description.setObjectName("description");
    addCategories(category);
    form.addRow("Автор:", &author);
    form.addRow("Тема:", &title);
    form.addRow("Описание:", &description);
    form.addRow("Категория:", &category);

    int ticketId = 0;
    addDialogButtons(dialog, form, [&]
    {
        ticketId = system.registerTicket(author.currentData().toInt(), title.text().toStdString(),
            description.text().toStdString(), categoryFromInt(category.currentData().toInt()));
    });
    if (dialog.exec() == QDialog::Accepted)
    {
        refreshTickets(ticketId); // После регистрации выделяем новую заявку.
    }
}

void MainWindow::classifyTicket() // Открываем форму смены категории выбранной заявки.
{
    const int id = selectedTicketId();
    if (id == 0)
    {
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Сменить категорию");
    QFormLayout form(&dialog);
    QComboBox category(&dialog);
    addCategories(category);
    category.setCurrentIndex(category.findData(static_cast<int>(system.getTicket(id).getCategory()))); // Начинаем с текущей категории заявки.
    form.addRow("Категория:", &category);
    addDialogButtons(dialog, form, [&] { system.classifyTicket(id, categoryFromInt(category.currentData().toInt())); });
    if (dialog.exec() == QDialog::Accepted)
    {
        refreshTickets(id);
    }
}

void MainWindow::assignTicket() // Открываем форму назначения исполнителя.
{
    const int id = selectedTicketId();
    if (id == 0)
    {
        return;
    }
    const Ticket& ticket = system.getTicket(id);
    QDialog dialog(this);
    dialog.setWindowTitle("Назначить исполнителя");
    QFormLayout form(&dialog);
    QComboBox agent(&dialog);
    for (const User* user : system.getUsers())
    {
        if (user->canHandle(ticket.getCategory())) // Предлагаем только тех, кто принимает категорию заявки.
        {
            agent.addItem(QString("%1 · %2").arg(user->getId()).arg(QString::fromStdString(user->getName())), user->getId());
        }
    }
    if (agent.count() == 0) // Подсказываем, где добавить исполнителя нужной категории.
    {
        QMessageBox::information(this, "Нет исполнителей", "Добавьте исполнителя с нужной специализацией во вкладке «Пользователи».");
        return;
    }
    const int current = agent.findData(ticket.getAssigneeId());
    if (current >= 0) // В списке сразу выделяем текущего исполнителя, если он есть.
    {
        agent.setCurrentIndex(current);
    }
    form.addRow("Исполнитель:", &agent);
    addDialogButtons(dialog, form, [&] { system.assignTicket(id, agent.currentData().toInt()); });
    if (dialog.exec() == QDialog::Accepted)
    {
        refreshTickets(id);
    }
}

void MainWindow::runTicketAction(const std::function<void(int)>& action) // Выполняем действие кнопки над выбранной заявкой.
{
    const int id = selectedTicketId();
    if (id == 0)
    {
        return;
    }
    try
    {
        action(id); // Вызываем операцию модели перед обновлением таблицы.
        refreshTickets(id);
    }
    catch (const std::exception& error)
    {
        QMessageBox::warning(this, "Заявка", QString::fromUtf8(error.what()));
    }
}

QFileDialog* MainWindow::createFileDialog(const QString& title) // Готовим общий диалог открытия и сохранения.
{
    QFileDialog* dialog = new QFileDialog(this);
    dialog->setOption(QFileDialog::DontUseNativeDialog); // Показываем форму Qt внутри приложения.
    dialog->setAttribute(Qt::WA_DeleteOnClose); // Qt удалит диалог после закрытия.
    dialog->setWindowTitle(title);
    dialog->setDirectory(fileDirectory); // Сразу открываем последнюю использованную папку.
    return dialog;
}

void MainWindow::saveFile() // Предлагаем имя файла и подтверждаем путь в диалоге.
{
    QFileDialog* dialog = createFileDialog("Сохранить данные");
    dialog->setAcceptMode(QFileDialog::AcceptSave);
    dialog->setNameFilters({"Текстовые файлы (*.txt)", "Все файлы (*)"});
    dialog->setDefaultSuffix("txt");
    dialog->selectFile("заявки.txt");
    dialog->setLabelText(QFileDialog::Accept, "Сохранить");
    dialog->setLabelText(QFileDialog::Reject, "Отмена");
    connect(dialog, &QDialog::accepted, this, [this, dialog]
    {
        const QString path = dialog->selectedFiles().value(0);
        if (!path.isEmpty())
        {
            saveToPath(path);
        }
    });
    dialog->QDialog::open(); // Главное окно продолжает обрабатывать события.
}

void MainWindow::saveToPath(const QString& path) // Сохраняем данные и сообщаем результат в окне.
{
    try
    {
        system.saveToFile(QFile::encodeName(path).toStdString()); // Используем тот же формат V1, что и в консоли.
        fileDirectory = QFileInfo(path).absolutePath();
        statusBar()->showMessage("Сохранено: " + QDir::toNativeSeparators(path));
    }
    catch (const std::exception& error)
    {
        QMessageBox::warning(this, "Сохранение", QString::fromUtf8(error.what()));
    }
}

void MainWindow::openFile() // Предлагаем выбрать существующий файл.
{
    QFileDialog* dialog = createFileDialog("Открыть данные");
    dialog->setFileMode(QFileDialog::ExistingFile);
    dialog->setNameFilter("Все файлы (*)"); // Показываем и сохранения без расширения.
    dialog->setLabelText(QFileDialog::Accept, "Открыть");
    dialog->setLabelText(QFileDialog::Reject, "Отмена");
    connect(dialog, &QDialog::accepted, this, [this, dialog]
    {
        const QString path = dialog->selectedFiles().value(0);
        if (!path.isEmpty())
        {
            loadFromPath(path);
        }
    });
    dialog->QDialog::open();
}

void MainWindow::loadFromPath(const QString& path) // Подтверждаем замену данных и обновляем обе таблицы.
{
    if (!system.getUsers().empty() && QMessageBox::question(this, "Загрузка данных", "Загрузка заменит текущие данные. Продолжить?")
        != QMessageBox::Yes)
    {
        return;
    }
    try
    {
        system.loadFromFile(QFile::encodeName(path).toStdString()); // Модель проверяет содержимое файла до замены данных.
        fileDirectory = QFileInfo(path).absolutePath();
        refreshUsers(); // Показываем загруженных пользователей и заявки.
        refreshTickets();
        statusBar()->showMessage("Загружено: " + QDir::toNativeSeparators(path));
    }
    catch (const std::exception& error)
    {
        QMessageBox::warning(this, "Загрузка", QString::fromUtf8(error.what()));
    }
}

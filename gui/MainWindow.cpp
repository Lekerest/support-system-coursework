#include "MainWindow.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <exception>

namespace
{
const Category availableCategories[] = {Category::Technical, Category::Account, Category::Other};

void setupTable(QTableWidget& table, const QStringList& headings, int stretchColumn) // Настраиваем таблицу для просмотра и выбора строк.
{
    table.setColumnCount(headings.size());
    table.setHorizontalHeaderLabels(headings);
    table.setEditTriggers(QAbstractItemView::NoEditTriggers);
    table.setSelectionBehavior(QAbstractItemView::SelectRows);
    table.setSelectionMode(QAbstractItemView::SingleSelection);
    table.setAlternatingRowColors(true);
    table.verticalHeader()->hide();
    table.horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table.horizontalHeader()->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
}

void addCategories(QComboBox& list) // Показываем название, а в значение пункта кладём код категории.
{
    for (Category category : availableCategories)
    {
        list.addItem(QString::fromStdString(categoryName(category)), static_cast<int>(category));
    }
}

void addDialogButtons(QDialog& dialog, QFormLayout& form, const std::function<void()>& apply)
{
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText("Готово");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    form.addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, apply]
    {
        try
        {
            apply(); // Закрываем форму только после успешной операции.
            dialog.accept();
        }
        catch (const std::exception& error)
        {
            QMessageBox::warning(&dialog, "Проверьте данные", QString::fromUtf8(error.what()));
        }
    });
}
}

MainWindow::MainWindow()
{
    setWindowTitle("Служба поддержки");
    resize(1000, 650);
    setMinimumSize(820, 510);

    QWidget* content = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(content);
    QHBoxLayout* files = new QHBoxLayout;
    QPushButton* open = new QPushButton("Открыть файл…", content);
    QPushButton* save = new QPushButton("Сохранить в файл…", content);
    open->setObjectName("openFile");
    save->setObjectName("saveFile");
    files->addWidget(open);
    files->addWidget(save);
    files->addStretch();
    layout->addLayout(files);

    QTabWidget* tabs = new QTabWidget(content);
    tabs->addTab(createTicketsPage(), "Заявки");
    tabs->addTab(createUsersPage(), "Пользователи");
    layout->addWidget(tabs);
    setCentralWidget(content);

    connect(open, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(save, &QPushButton::clicked, this, &MainWindow::saveFile);
    refreshUsers();
    refreshTickets();
}

QWidget* MainWindow::createTicketsPage()
{
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    QHBoxLayout* createRow = new QHBoxLayout;
    QPushButton* create = new QPushButton("Новая заявка…", page);
    create->setObjectName("newTicket");
    createRow->addWidget(create);
    createRow->addStretch();
    layout->addLayout(createRow);

    tickets = new QTableWidget(page);
    tickets->setObjectName("tickets");
    setupTable(*tickets, {"№", "Тема", "Категория", "Статус", "Исполнитель"}, 1);
    layout->addWidget(tickets, 1);

    layout->addWidget(new QLabel("Карточка заявки", page));
    details = new QPlainTextEdit(page);
    details->setReadOnly(true);
    details->setMaximumHeight(115);
    details->setPlaceholderText("Выберите заявку в таблице.");
    layout->addWidget(details);

    QHBoxLayout* actions = new QHBoxLayout;
    classifyButton = new QPushButton("Сменить категорию…", page);
    assignButton = new QPushButton("Назначить…", page);
    unassignButton = new QPushButton("Снять назначение", page);
    startButton = new QPushButton("Начать работу", page);
    closeButton = new QPushButton("Закрыть заявку", page);
    classifyButton->setObjectName("classify");
    assignButton->setObjectName("assign");
    unassignButton->setObjectName("unassign");
    startButton->setObjectName("start");
    closeButton->setObjectName("closeTicket");
    actions->addWidget(classifyButton);
    actions->addWidget(assignButton);
    actions->addWidget(unassignButton);
    actions->addStretch();
    actions->addWidget(startButton);
    actions->addWidget(closeButton);
    layout->addLayout(actions);

    connect(tickets, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateTicketDetails);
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
    connect(closeButton, &QPushButton::clicked, this, [this]
    {
        runTicketAction([this](int id) { system.closeTicket(id); });
    });
    return page;
}

QWidget* MainWindow::createUsersPage()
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
    actions->addStretch();
    layout->addLayout(actions);

    users = new QTableWidget(page);
    users->setObjectName("users");
    setupTable(*users, {"№", "Имя", "Роль", "Специализации"}, 1);
    layout->addWidget(users);
    connect(user, &QPushButton::clicked, this, [this] { addUser(false); });
    connect(agent, &QPushButton::clicked, this, [this] { addUser(true); });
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
            if (ticket.getId() == ticketId)
            {
                tickets->selectRow(row);
            }
        }
        if (tickets->currentRow() < 0 && tickets->rowCount() > 0)
        {
            tickets->selectRow(0);
        }
    }
    updateTicketDetails();
}

void MainWindow::refreshUsers()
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
        const int row = users->rowCount();
        users->insertRow(row);
        users->setItem(row, 0, new QTableWidgetItem(QString::number(user->getId())));
        users->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(user->getName())));
        users->setItem(row, 2, new QTableWidgetItem(specializations.isEmpty() ? "Пользователь" : "Исполнитель"));
        users->setItem(row, 3, new QTableWidgetItem(specializations.join(", ")));
    }
}

int MainWindow::selectedTicketId() const
{
    QTableWidgetItem* number = tickets->item(tickets->currentRow(), 0);
    return number == nullptr ? 0 : number->text().toInt(); // Ноль означает, что заявка не выбрана.
}

void MainWindow::updateTicketDetails()
{
    const int id = selectedTicketId();
    if (id == 0)
    {
        details->clear();
        classifyButton->setEnabled(false);
        assignButton->setEnabled(false);
        unassignButton->setEnabled(false);
        startButton->setEnabled(false);
        closeButton->setEnabled(false);
        return;
    }
    const Ticket& ticket = system.getTicket(id);
    const Status status = ticket.getStatus();
    details->setPlainText(QString("Автор: %1\nТема: %2\n\n%3")
        .arg(QString::fromStdString(system.getUser(ticket.getRequesterId()).getName()),
             QString::fromStdString(ticket.getTitle()), QString::fromStdString(ticket.getDescription())));
    classifyButton->setEnabled(ticket.isBeforeStart());
    assignButton->setEnabled(ticket.isBeforeStart());
    unassignButton->setEnabled(status == Status::Assigned);
    startButton->setEnabled(status == Status::Assigned);
    closeButton->setEnabled(status == Status::InProgress);
}

void MainWindow::addUser(bool agent)
{
    QDialog dialog(this);
    dialog.setWindowTitle(agent ? "Добавить исполнителя" : "Добавить пользователя");
    QFormLayout form(&dialog);
    QLineEdit name(&dialog);
    name.setObjectName("name");
    form.addRow("Имя:", &name);
    QCheckBox technical("Техническая", &dialog);
    QCheckBox account("Учётная запись", &dialog);
    QCheckBox other("Другое", &dialog);
    technical.setObjectName("technical");
    if (agent)
    {
        form.addRow("Специализации:", &technical);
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
        std::vector<Category> categories;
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
        refreshUsers();
    }
}

void MainWindow::registerTicket()
{
    const std::vector<const User*> authors = system.getUsers();
    if (authors.empty())
    {
        QMessageBox::information(this, "Нет авторов", "Добавьте пользователя на вкладке «Пользователи».");
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Новая заявка");
    dialog.setMinimumWidth(430);
    QFormLayout form(&dialog);
    QComboBox author(&dialog);
    for (const User* user : authors)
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
        refreshTickets(ticketId);
    }
}

void MainWindow::classifyTicket()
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
    category.setCurrentIndex(category.findData(static_cast<int>(system.getTicket(id).getCategory())));
    form.addRow("Категория:", &category);
    addDialogButtons(dialog, form, [&] { system.classifyTicket(id, categoryFromInt(category.currentData().toInt())); });
    if (dialog.exec() == QDialog::Accepted)
    {
        refreshTickets(id);
    }
}

void MainWindow::assignTicket()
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
    if (agent.count() == 0)
    {
        QMessageBox::information(this, "Нет исполнителей", "Добавьте исполнителя с нужной специализацией во вкладке «Пользователи».");
        return;
    }
    const int current = agent.findData(ticket.getAssigneeId());
    if (current >= 0)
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

void MainWindow::runTicketAction(const std::function<void(int)>& action)
{
    const int id = selectedTicketId();
    if (id == 0)
    {
        return;
    }
    try
    {
        action(id);
        refreshTickets(id);
    }
    catch (const std::exception& error)
    {
        QMessageBox::warning(this, "Заявка", QString::fromUtf8(error.what()));
    }
}

void MainWindow::saveFile()
{
    const QString path = QFileDialog::getSaveFileName(this, "Сохранить данные", "заявки.txt", "Текстовые файлы (*.txt);;Все файлы (*)");
    if (path.isEmpty())
    {
        return;
    }
    try
    {
        system.saveToFile(QFile::encodeName(path).toStdString()); // Используем тот же формат V1, что и в консоли.
        statusBar()->showMessage("Данные сохранены", 5000);
    }
    catch (const std::exception& error)
    {
        QMessageBox::warning(this, "Сохранение", QString::fromUtf8(error.what()));
    }
}

void MainWindow::openFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Открыть данные", {}, "Текстовые файлы (*.txt);;Все файлы (*)");
    if (path.isEmpty())
    {
        return;
    }
    if (!system.getUsers().empty() && QMessageBox::question(this, "Загрузка данных", "Загрузка заменит текущие данные. Продолжить?")
        != QMessageBox::Yes)
    {
        return;
    }
    try
    {
        system.loadFromFile(QFile::encodeName(path).toStdString());
        refreshUsers();
        refreshTickets();
        statusBar()->showMessage("Данные загружены", 5000);
    }
    catch (const std::exception& error)
    {
        QMessageBox::warning(this, "Загрузка", QString::fromUtf8(error.what()));
    }
}

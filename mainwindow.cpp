#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "database.h"
#include "taskmodel.h"
#include "services/todo_crud.h"
#include "services/notification_service.h"


#include <QSqlRecord>
#include <QSqlError>
#include <QMessageBox>
#include <QAbstractItemView>
#include <QPushButton>
#include <QDate>
#include <QTableView>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , openModel(new TaskModel(this, Database::db()))
    , archivedModel(new TaskModel(this, Database::db()))
{
    ui->setupUi(this);

    ui->btnAdd->setObjectName("btnAdd");
    ui->btnDelete->setObjectName("btnDelete");
    ui->btnToggleDone->setObjectName("btnToggleDone");
    ui->btnBackTasks->setObjectName("btnBackTasks");


    QString style = R"(

QMainWindow {
    background: #F6F7FB;
    font-family: "Segoe UI";
    font-size: 12px;
}

QWidget#centralwidget {
    background: transparent;
}
QStackedWidget#stackedWidget {
    background: transparent;
    border: none;
}

QWidget#pageWelcome {
    background: qlineargradient(
        x1:0, y1:0, x2:1, y2:1,
        stop:0 #1E3A8A,
        stop:1 #0EA5E9
    );
}

QWidget#pageTasks, QWidget#pageCreate, QWidget#pageArchived {
    background: #F6F7FB;
}

QWidget#welcomeBox {
    background: rgba(255,255,255,0.85);
    border: 1px solid #E3E6EE;
    border-radius: 16px;
    padding: 14px;
}

QLineEdit, QComboBox, QDateEdit, QPlainTextEdit {
    background: #FFFFFF;
    border: 1px solid #DADDE5;
    border-radius: 10px;
    padding: 7px 10px;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QPlainTextEdit:focus {
    border: 1px solid #2F6BFF;
}

QPushButton {
    background: #FFFFFF;
    border: 1px solid #DADDE5;
    border-radius: 10px;
    padding: 8px 14px;
}
QPushButton:hover { background: #EEF2FF; }

QPushButton#btnAdd {
    background: #2F6BFF;
    color: #FFFFFF;
    border: none;
    font-weight: 600;
}
QPushButton#btnAdd:hover { background: #2457D6; }

QPushButton#btnToggleDone {
    background: #FF8A00;
    color: #FFFFFF;
    border: none;
    font-weight: 600;
}
QPushButton#btnToggleDone:hover { background: #E17800; }

QPushButton#btnDelete {
    background: #E74C3C;
    color: #FFFFFF;
    border: none;
    font-weight: 600;
}
QPushButton#btnDelete:hover { background: #C93C2F; }

QTableView {
    background: #FFFFFF;
    border: 1px solid #E3E6EE;
    border-radius: 12px;
    gridline-color: #EEF1F7;
    selection-background-color: #DCE7FF;
    selection-color: #111;
}
QHeaderView::section {
    background: #FFFFFF;
    border: none;
    border-bottom: 1px solid #E3E6EE;
    padding: 8px;
    font-weight: 600;
    color: #333;
}

QListWidget {
    background: #FFFFFF;
    border: 1px solid #E3E6EE;
    border-radius: 12px;
    padding: 6px;
}
QListWidget::item { padding: 8px; border-radius: 8px; }
QListWidget::item:selected { background: #DCE7FF; }

)";

    this->setStyleSheet(style);

    ui->dateEditFilter->setDate(QDate(2000, 1, 1));
    ui->dateEditArchive->setDate(QDate(2000, 1, 1));

    ui->dateEditDue->setDate(QDate::currentDate());

    notificationsTimer = new QTimer(this);

    notificationsTimer->setInterval(30000);

    connect(
        notificationsTimer,
        &QTimer::timeout,
        this,
        &MainWindow::loadNotifications
        );

    // -------- SEARCH TIMER (DEBOUNCE) --------
    searchTimer = new QTimer(this);
    searchTimer->setSingleShot(true);
    searchTimer->setInterval(300);

    connect(ui->lineEditSearch, &QLineEdit::textChanged,
            this, &MainWindow::applyTaskFilters);

    connect(ui->comboCategoryFilter, &QComboBox::currentTextChanged,
            this, &MainWindow::applyTaskFilters);

    connect(ui->dateEditFilter, &QDateEdit::dateChanged,
            this, &MainWindow::applyTaskFilters);
    connect(ui->lineEditSearch, &QLineEdit::textChanged, this, [this]() {
        searchTimer->start();
    });

    connect(ui->lineEditArchiveSearch, &QLineEdit::textChanged,
            this, &MainWindow::applyArchivedFilters);

    connect(ui->comboArchiveCategory, &QComboBox::currentTextChanged,
            this, &MainWindow::applyArchivedFilters);

    connect(ui->dateEditArchive, &QDateEdit::dateChanged,
            this, &MainWindow::applyArchivedFilters);
    connect(searchTimer, &QTimer::timeout, this, &MainWindow::performSearch);


    if (!ui->centralwidget->layout()) {
        auto *layout = new QVBoxLayout(ui->centralwidget);
        layout->setContentsMargins(0,0,0,0);
        layout->addWidget(ui->stackedWidget);
    }

    ui->stackedWidget->setCurrentWidget(ui->pageWelcome);

    connect(ui->btnOpenTasks, &QPushButton::clicked, this, &MainWindow::openTasksPage);
    connect(ui->btnArchived,  &QPushButton::clicked, this, &MainWindow::openArchivedPage);
    connect(ui->btnCreate, &QPushButton::clicked, this, &MainWindow::openCreatePage);

    connect(ui->btnBack,         &QPushButton::clicked, this, &MainWindow::backToWelcome);
    connect(ui->btnBackTasks, &QPushButton::clicked,
            this, &MainWindow::backToWelcome);
    connect(ui->btnBackFromArchive, &QPushButton::clicked, this, &MainWindow::backToWelcome);

    connect(ui->lineEditSearch, &QLineEdit::textChanged,
            this, &MainWindow::applyTaskFilters);

    connect(ui->comboCategoryFilter, &QComboBox::currentTextChanged,
            this, &MainWindow::applyTaskFilters);

    connect(ui->dateEditFilter, &QDateEdit::dateChanged,
            this, &MainWindow::applyTaskFilters);

    connect(ui->lineEditSearch, &QLineEdit::returnPressed,
            this, &MainWindow::applyTaskFilters);

    connect(ui->lineEditTask, &QLineEdit::returnPressed,
            this, &MainWindow::addTask);

    ui->btnAdd->setDefault(true);
    ui->btnAdd->setAutoDefault(true);

    // ---- Models ----
    openModel->setTable("todo");
    openModel->setFilter("archived = 0");
    openModel->setEditStrategy(QSqlTableModel::OnFieldChange);
    if (!openModel->select()) {
        QMessageBox::critical(this, "DB Error", openModel->lastError().text());
        return;
    }

    archivedModel->setTable("todo");
    archivedModel->setFilter("archived = 1");
    archivedModel->setEditStrategy(QSqlTableModel::OnFieldChange);
    if (!archivedModel->select()) {
        QMessageBox::critical(this, "DB Error", archivedModel->lastError().text());
        return;
    }

    // Column titles (same for both)
    openModel->setHeaderData(1, Qt::Horizontal, "Title");
    openModel->setHeaderData(2, Qt::Horizontal, "Description");
    openModel->setHeaderData(3, Qt::Horizontal, "Category");
    openModel->setHeaderData(4, Qt::Horizontal, "Due date");
    openModel->setHeaderData(5, Qt::Horizontal, "Done");

    archivedModel->setHeaderData(1, Qt::Horizontal, "Title");
    archivedModel->setHeaderData(2, Qt::Horizontal, "Description");
    archivedModel->setHeaderData(3, Qt::Horizontal, "Category");
    archivedModel->setHeaderData(4, Qt::Horizontal, "Due date");
    archivedModel->setHeaderData(5, Qt::Horizontal, "Done");

    // ---- Views ----
    setupView(ui->tableViewTasks, openModel);
    setupView(ui->tableViewArchived, archivedModel);

    // Placeholder
    ui->lineEditTask->setPlaceholderText("Enter task...");

    // ---- Buttons (Open tasks page) ----
    connect(ui->btnAdd,    &QPushButton::clicked, this, &MainWindow::addTask);
    connect(ui->btnDelete, &QPushButton::clicked, this, &MainWindow::deleteTask);
    connect(ui->btnToggleDone, &QPushButton::clicked, this, &MainWindow::toggleDone);

    //---- Buttons (Archived page) ----
    connect(ui->btnRestore,        &QPushButton::clicked, this, &MainWindow::restoreTask);
    connect(ui->btnDeleteArchived, &QPushButton::clicked, this, &MainWindow::deleteArchivedTask);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupView(QTableView *view, TaskModel *m)
{
    view->setModel(m);

    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);

    view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);

    // hide technical columns
    view->setColumnHidden(0, true); // id
    view->setColumnHidden(6, true); // archived
    view->setColumnHidden(7, true); // created_at
    view->setColumnHidden(8, true); // updated_at
}

int MainWindow::selectedRow(QTableView *view) const
{
    QModelIndex idx = view->currentIndex();
    if (!idx.isValid()) return -1;
    return idx.row();
}

// -------- Navigation --------
void MainWindow::openTasksPage()
{
    ui->stackedWidget->setCurrentWidget(ui->pageTasks);
    openModel->select();
    loadNotifications();
    notificationsTimer->start();

}

void MainWindow::openArchivedPage()
{
    ui->stackedWidget->setCurrentWidget(ui->pageArchived);
    archivedModel->select();
}

void MainWindow::backToWelcome()
{
    ui->stackedWidget->setCurrentWidget(ui->pageWelcome);
}

void MainWindow::openCreatePage()
{
    notificationsTimer->stop();
    ui->stackedWidget->setCurrentWidget(ui->pageCreate);
}

// -------- Open tasks actions --------
void MainWindow::addTask()
{
    QString title = ui->lineEditTask->text().trimmed();

    if (title.isEmpty()) {
        QMessageBox::information(this, "Empty", "Please enter a title.");
        return;
    }

    Todo todo(
        0,
        title,
        ui->textEditDescription->toPlainText().trimmed(),
        ui->comboCategory->currentText(),
        ui->dateEditDue->date(),
        false,
        false
        );

    if (!TodoCrud::createTodo(todo)) {
        QMessageBox::critical(this, "Error", "Failed to create todo");
        return;
    }

    // Clear UI
    ui->lineEditTask->clear();
    ui->textEditDescription->clear();

    // Refresh table (still using TaskModel)
    openModel->select();
    loadNotifications();

}

void MainWindow::deleteTask()
{
    int row = selectedRow(ui->tableViewTasks);
    if (row < 0) {
        QMessageBox::information(this, "Select", "Select a task first.");
        return;
    }

    QMessageBox msg(this);
    msg.setWindowTitle("Delete task");
    msg.setText("What do you want to do with this task?");
    msg.setIcon(QMessageBox::Question);

    QPushButton *archiveBtn = msg.addButton("Archive", QMessageBox::AcceptRole);
    QPushButton *deleteBtn  = msg.addButton("Delete permanently", QMessageBox::DestructiveRole);
    QPushButton *cancelBtn  = msg.addButton("Cancel", QMessageBox::RejectRole);

    msg.exec();
    if (msg.clickedButton() == cancelBtn) return;

    if (msg.clickedButton() == archiveBtn) {
        openModel->setData(openModel->index(row, 6), 1); // archived=1
    } else if (msg.clickedButton() == deleteBtn) {
        openModel->removeRow(row);
    }

    if (!openModel->submitAll()) {
        QMessageBox::critical(this, "Error", openModel->lastError().text());
        openModel->revertAll();
        return;
    }

    openModel->select();
    archivedModel->select();
    loadNotifications();

}

void MainWindow::toggleDone()
{
    QModelIndex index = ui->tableViewTasks->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, "Select", "Select a task first.");
        return;
    }

    int row = index.row();

    // Build Todo from openModel (NOT model)
    Todo todo;
    todo.id = openModel->data(openModel->index(row, 0)).toInt();   // id
    todo.title = openModel->data(openModel->index(row, 1)).toString();
    todo.description = openModel->data(openModel->index(row, 2)).toString();
    todo.category = openModel->data(openModel->index(row, 3)).toString();
    todo.dueDate = openModel->data(openModel->index(row, 4)).toDate();

    bool currentStatus = openModel->data(openModel->index(row, 5)).toInt() == 1;
    todo.status = !currentStatus;   // toggle
    todo.archived = false;

    // Call backend service
    if (!TodoCrud::updateTodo(todo)) {
        QMessageBox::critical(this, "Error", "Failed to update status");
        return;
    }

    // Refresh tables
    openModel->select();
    loadNotifications();

}



//-------- Archived actions --------
void MainWindow::restoreTask()
{
    int row = selectedRow(ui->tableViewArchived);
    if (row < 0) {
        QMessageBox::information(this, "Select", "Select a task to restore.");
        return;
    }

    archivedModel->setData(archivedModel->index(row, 6), 0); // archived=0

    if (!archivedModel->submitAll()) {
        QMessageBox::critical(this, "Error", archivedModel->lastError().text());
        archivedModel->revertAll();
        return;
    }

    archivedModel->select();
    openModel->select();
}

void MainWindow::deleteArchivedTask()
{
    int row = selectedRow(ui->tableViewArchived);
    if (row < 0) {
        QMessageBox::information(this, "Select", "Select a task to delete.");
        return;
    }

    archivedModel->removeRow(row);

    if (!archivedModel->submitAll()) {
        QMessageBox::critical(this, "Error", archivedModel->lastError().text());
        archivedModel->revertAll();
        return;
    }

    archivedModel->select();
}


void MainWindow::performSearch()
{
    QString text = ui->lineEditSearch->text().trimmed();

    if (text.isEmpty()) {
        openModel->setFilter("archived = 0");
    } else {
        openModel->setFilter(
            QString(
                "archived = 0 AND "
                "(title LIKE '%%1%' "
                "OR description LIKE '%%1%' "
                "OR category LIKE '%%1%')"
                ).arg(text)
            );
    }

    openModel->select();
}

void MainWindow::applyTaskFilters()
{
    QStringList filters;

    filters << "archived = 0";

    //  Text search
    QString text = ui->lineEditSearch->text().trimmed();
    if (!text.isEmpty()) {
        text.replace("'", "''"); // SQL safe
        filters << QString(
                       "(title LIKE '%%1%' OR description LIKE '%%1%' OR category LIKE '%%1%')"
                       ).arg(text);
    }

    //  Category filter
    QString category = ui->comboCategoryFilter->currentText();
    if (!category.isEmpty() && category != "All") {
        category.replace("'", "''");
        filters << QString("category = '%1'").arg(category);
    }

    //  Date filter (ignore default date)
    QDate date = ui->dateEditFilter->date();
    if (date != QDate(2000, 1, 1)) {
        filters << QString("due_date = '%1'")
        .arg(date.toString("yyyy-MM-dd"));
    }

    // Apply filter
    openModel->setFilter(filters.join(" AND "));
    openModel->select();
}


QString MainWindow::buildWhereClause(const QString& text,
                                     const QString& category,
                                     const QDate& date,
                                     bool archived) const
{
    QString where = QString("archived = %1").arg(archived ? 1 : 0);

    QString t = text.trimmed();
    if (!t.isEmpty()) {
        // escape ' to avoid breaking SQL string
        t.replace("'", "''");
        where += QString(
                     " AND (title LIKE '%%1%' OR description LIKE '%%1%' OR category LIKE '%%1%')"
                     ).arg(t);
    }

    if (!category.isEmpty() && category != "All") {
        QString c = category;
        c.replace("'", "''");
        where += QString(" AND category = '%1'").arg(c);
    }

    // date filter (ignore default date 2000-01-01)
    if (date.isValid() && date != QDate(2000, 1, 1)) {
        where += QString(" AND due_date = '%1'").arg(date.toString("yyyy-MM-dd"));
    }

    return where;
}

void MainWindow::applyArchivedFilters()
{
    QString text = ui->lineEditArchiveSearch->text();
    QString category = ui->comboArchiveCategory->currentText();
    QDate date = ui->dateEditArchive->date();

    QString where = buildWhereClause(text, category, date, true);

    archivedModel->setFilter(where);
    archivedModel->select();
}


void MainWindow::loadNotifications()
{
    ui->listNotifications->clear();

    QVector<QString> notes = NotificationService::checkNotifications();

    if (notes.isEmpty()) {
        ui->listNotifications->addItem("No notifications 🎉");
        return;
    }

    for (const QString &note : notes) {
        QListWidgetItem *item = new QListWidgetItem("🔔 " + note);
        item->setForeground(Qt::darkRed);
        ui->listNotifications->addItem(item);
    }
}

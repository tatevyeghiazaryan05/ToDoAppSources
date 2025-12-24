#include "mainwindow.h"
#include "database.h"
#include "services/todo_crud.h"
#include <QDebug>


#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    if (!Database::init()) {
        QMessageBox::critical(nullptr, "Database Error", "Failed to initialize database");
        return -1;
    }
    auto todos = TodoCrud::getAllTodos();
    qDebug() << "Todos count:" << todos.size();

    for (const auto& t : todos) {
        qDebug() << t.id << t.title << t.archived;
    }


    MainWindow w;
    w.show();
    return a.exec();
}

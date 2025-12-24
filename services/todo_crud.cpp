#include "todo_crud.h"
#include "database/database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

// -------------------- CREATE --------------------
bool TodoCrud::createTodo(const Todo& todo)
{
    QSqlQuery query(Database::db());
    query.prepare(
        "INSERT INTO todo "
        "(title, description, category, due_date, status, archived, created_at, updated_at) "
        "VALUES (?, ?, ?, ?, ?, ?, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)"
        );

    query.addBindValue(todo.title);
    query.addBindValue(todo.description);
    query.addBindValue(todo.category);
    query.addBindValue(todo.dueDate);
    query.addBindValue(todo.status ? 1 : 0);
    query.addBindValue(todo.archived ? 1 : 0);

    if (!query.exec()) {
        qDebug() << "createTodo failed:" << query.lastError().text();
        return false;
    }
    return true;
}

// -------------------- UPDATE --------------------
bool TodoCrud::updateTodo(const Todo& todo)
{
    if (todo.id <= 0) {
        qDebug() << "updateTodo failed: invalid id";
        return false;
    }

    QSqlQuery query(Database::db());
    query.prepare(
        "UPDATE todo SET "
        "title = :title, "
        "description = :description, "
        "category = :category, "
        "due_date = :due_date, "
        "status = :status, "
        "archived = :archived, "
        "updated_at = CURRENT_TIMESTAMP "
        "WHERE id = :id"
        );

    query.bindValue(":id", todo.id);
    query.bindValue(":title", todo.title);
    query.bindValue(":description", todo.description);
    query.bindValue(":category", todo.category);

    if (todo.dueDate.isValid())
        query.bindValue(":due_date", todo.dueDate);
    else
        query.bindValue(":due_date", QVariant(QVariant::Date));

    query.bindValue(":status", todo.status ? 1 : 0);
    query.bindValue(":archived", todo.archived ? 1 : 0);

    if (!query.exec()) {
        qDebug() << "updateTodo failed:" << query.lastError().text();
        return false;
    }
    return true;
}

// -------------------- ARCHIVE (soft delete) --------------------
bool TodoCrud::archiveTodo(int todoId)
{
    QSqlQuery query(Database::db());
    query.prepare(
        "UPDATE todo "
        "SET archived = 1, updated_at = CURRENT_TIMESTAMP "
        "WHERE id = :id"
        );
    query.bindValue(":id", todoId);

    if (!query.exec()) {
        qDebug() << "archiveTodo failed:" << query.lastError().text();
        return false;
    }
    return true;
}

// -------------------- DELETE (permanent) --------------------
bool TodoCrud::deleteTodo(int todoId)
{
    QSqlQuery query(Database::db());
    query.prepare("DELETE FROM todo WHERE id = :id");
    query.bindValue(":id", todoId);

    if (!query.exec()) {
        qDebug() << "deleteTodo failed:" << query.lastError().text();
        return false;
    }
    return true;
}

// -------------------- GET ALL (not archived) --------------------
QVector<Todo> TodoCrud::getAllTodos()
{
    QVector<Todo> result;

    QSqlQuery query(Database::db());
    query.prepare(
        "SELECT id, title, description, category, due_date, status, archived, created_at, updated_at "
        "FROM todo "
        "WHERE archived = 0 "
        "ORDER BY id DESC"
        );

    if (!query.exec()) {
        qDebug() << "getAllTodos failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        Todo t(
            query.value("id").toInt(),
            query.value("title").toString(),
            query.value("description").toString(),
            query.value("category").toString(),
            query.value("due_date").toDate(),
            query.value("status").toInt() == 1,
            query.value("archived").toInt() == 1
            );

        t.created_at = query.value("created_at").toDateTime();
        t.updated_at = query.value("updated_at").toDateTime();

        result.push_back(t);
    }

    return result;
}

bool TodoCrud::updateTodoStatus(int id, bool done)
{
    QSqlQuery query(Database::db());
    query.prepare(
        "UPDATE todo SET status = ?, updated_at = CURRENT_TIMESTAMP WHERE id = ?"
        );

    query.addBindValue(done ? 1 : 0);
    query.addBindValue(id);

    if (!query.exec()) {
        qDebug() << "UPDATE STATUS ERROR:" << query.lastError().text();
        return false;
    }

    return true;
}

QVector<Todo> TodoCrud::searchTodos(
    const QString& text,
    const QString& category,
    const QDate& dueDate,
    bool archived
    )
{
    QVector<Todo> result;

    QString sql =
        "SELECT id, title, description, category, due_date, status, archived, created_at, updated_at "
        "FROM todo WHERE archived = :archived ";

    if (!text.trimmed().isEmpty()) {
        sql +=
            "AND ("
            "LOWER(title) LIKE LOWER(:text) OR "
            "LOWER(description) LIKE LOWER(:text) OR "
            "LOWER(category) LIKE LOWER(:text)"
            ") ";
    }

    if (category != "All") {
        sql += "AND category = :category ";
    }

    if (dueDate.isValid()) {
        sql += "AND due_date = :due_date ";
    }

    sql += "ORDER BY created_at DESC";

    QSqlQuery query(Database::db());
    query.prepare(sql);

    query.bindValue(":archived", archived ? 1 : 0);

    if (!text.trimmed().isEmpty()) {
        query.bindValue(":text", "%" + text.trimmed() + "%");
    }

    if (category != "All") {
        query.bindValue(":category", category);
    }

    if (dueDate.isValid()) {
        query.bindValue(":due_date", dueDate);
    }

    if (!query.exec()) {
        qDebug() << "searchTodos failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        Todo t(
            query.value("id").toInt(),
            query.value("title").toString(),
            query.value("description").toString(),
            query.value("category").toString(),
            query.value("due_date").toDate(),
            query.value("status").toInt() == 1,
            query.value("archived").toInt() == 1
            );

        t.created_at = query.value("created_at").toDateTime();
        t.updated_at = query.value("updated_at").toDateTime();

        result.push_back(t);
    }

    return result;
}

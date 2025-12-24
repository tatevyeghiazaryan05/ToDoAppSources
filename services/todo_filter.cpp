#include "todo_filter.h"
#include "database/database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

static Todo rowToTodo(const QSqlQuery& query)
{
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

    return t;
}

// ---------------- UNFINISHED ----------------
QVector<Todo> TodoFilter::unfinished()
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE status = 0 AND archived = 0"
        );

    if (!query.exec()) {
        qDebug() << "unfinished filter failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

// ---------------- BY CATEGORY ----------------
QVector<Todo> TodoFilter::byCategory(const QString& category)
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE category = :category AND archived = 0"
        );
    query.bindValue(":category", category);

    if (!query.exec()) {
        qDebug() << "category filter failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

// ---------------- BY TITLE ----------------
QVector<Todo> TodoFilter::byTitle(const QString& text)
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE title LIKE :text AND archived = 0"
        );
    query.bindValue(":text", "%" + text + "%");

    if (!query.exec()) {
        qDebug() << "title filter failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

// ---------------- BY DUE DATE ----------------
QVector<Todo> TodoFilter::byDueDate(const QDate& date)
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE due_date = :date AND archived = 0"
        );
    query.bindValue(":date", date);

    if (!query.exec()) {
        qDebug() << "due date filter failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

// ----------------Get  archived

QVector<Todo> TodoFilter::archived()
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE archived = 1 "
        "ORDER BY updated_at DESC"
        );

    if (!query.exec()) {
        qDebug() << "archived filter failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

QVector<Todo> TodoFilter::archivedByCategory(const QString& category)
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE archived = 1 AND category = :category"
        );
    query.bindValue(":category", category);

    if (!query.exec()) {
        qDebug() << "archived category failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

QVector<Todo> TodoFilter::archivedByTitle(const QString& text)
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE archived = 1 AND title LIKE :text"
        );
    query.bindValue(":text", "%" + text + "%");

    if (!query.exec()) {
        qDebug() << "archived title failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

QVector<Todo> TodoFilter::archivedByDueDate(const QDate& date)
{
    QVector<Todo> result;
    QSqlQuery query(Database::db());

    query.prepare(
        "SELECT * FROM todo "
        "WHERE archived = 1 AND due_date = :date"
        );
    query.bindValue(":date", date);

    if (!query.exec()) {
        qDebug() << "archived date failed:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(rowToTodo(query));
    }

    return result;
}

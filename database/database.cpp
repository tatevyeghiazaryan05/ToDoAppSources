#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

QSqlDatabase Database::m_db = QSqlDatabase();

bool Database::init()
{
    // IMPORTANT: use ONE fixed connection name
    const QString connName = "todo_connection";

    // If already added, reuse it
    if (QSqlDatabase::contains(connName)) {
        m_db = QSqlDatabase::database(connName);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", connName);
        m_db.setDatabaseName("todo.db");
    }

    if (!m_db.open()) {
        qDebug() << "Failed to open database:" << m_db.lastError().text();
        return false;
    }

    qDebug() << "Database opened successfully";
    qDebug() << "DB file path:" << m_db.databaseName();

    QSqlQuery query(m_db);

    const QString createTable =
        "CREATE TABLE IF NOT EXISTS todo ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "title TEXT NOT NULL, "
        "description TEXT, "
        "category TEXT NOT NULL DEFAULT 'General', "
        "due_date TEXT, "
        "status INTEGER NOT NULL DEFAULT 0, "
        "archived INTEGER NOT NULL DEFAULT 0, "
        "reminder_at TEXT, "              // ⏰ NEW
        "reminder_sent INTEGER DEFAULT 0, " // ⏰ NEW
        "created_at TEXT DEFAULT CURRENT_TIMESTAMP, "
        "updated_at TEXT DEFAULT CURRENT_TIMESTAMP"
        ");";

    if (!query.exec(createTable)) {
        qDebug() << "Failed to create table:" << query.lastError().text();
        return false;
    }

    qDebug() << "Table 'tasks' is ready";
    return true;
}

QSqlDatabase Database::db()
{
    return m_db;
}

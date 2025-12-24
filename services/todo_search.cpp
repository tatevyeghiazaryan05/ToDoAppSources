#include "todo_search.h"
#include "database/database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QRegularExpression>

/* -------- Helper -------- */
static Todo makeTodo(QSqlQuery& q)
{
    Todo t(
        q.value("id").toInt(),
        q.value("title").toString(),
        q.value("description").toString(),
        q.value("category").toString(),
        q.value("due_date").toDate(),
        q.value("status").toInt() == 1,
        q.value("archived").toInt() == 1
        );

    t.created_at = q.value("created_at").toDateTime();
    t.updated_at = q.value("updated_at").toDateTime();

    return t;
}

/* -------- Core search -------- */
static QVector<Todo> searchInternal(const QString& text, bool archived)
{
    QVector<Todo> result;

    QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return result;

    QStringList words = trimmed
                            .toLower()
                            .split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);

    QString sql =
        "SELECT * FROM todo WHERE archived = :archived AND (";

    for (int i = 0; i < words.size(); ++i) {
        if (i > 0) sql += " AND ";

        sql += "(LOWER(title) LIKE :w" + QString::number(i) +
               " OR LOWER(description) LIKE :w" + QString::number(i) + ")";
    }

    sql += ") ORDER BY updated_at DESC";

    QSqlQuery query(Database::db());
    query.prepare(sql);
    query.bindValue(":archived", archived ? 1 : 0);

    for (int i = 0; i < words.size(); ++i) {
        query.bindValue(":w" + QString::number(i), "%" + words[i] + "%");
    }

    if (!query.exec()) {
        qDebug() << "SEARCH ERROR:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(makeTodo(query));
    }

    return result;
}

/* -------- Public API -------- */
QVector<Todo> TodoSearch::searchActive(const QString& text)
{
    return searchInternal(text, false);
}

QVector<Todo> TodoSearch::searchArchived(const QString& text)
{
    return searchInternal(text, true);
}

#include "todo.h"

Todo::Todo(
    int id,
    const QString& title,
    const QString& description,
    const QString& category,
    const QDate& dueDate,
    bool status,
    bool archived
    )
    : id(id),
    title(title),
    description(description),
    category(category),
    dueDate(dueDate),
    status(status),
    archived(archived)
{}

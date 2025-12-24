#include "notification_service.h"
#include "services/todo_crud.h"

#include <QDate>

QVector<QString> NotificationService::checkNotifications()
{
    QVector<QString> messages;

    QVector<Todo> todos = TodoCrud::getAllTodos(); // active only

    QDate today = QDate::currentDate();

    for (const Todo &t : todos) {

        if (t.archived)
            continue;

        // 🔴 Overdue
        if (!t.status && t.dueDate.isValid() && t.dueDate < today) {
            messages.push_back(
                "❗ Overdue task: " + t.title
                );
        }

        // 🟡 Due today
        else if (!t.status && t.dueDate == today) {
            messages.push_back(
                "📅 Task due today: " + t.title
                );
        }

        // 🔵 Tomorrow
        else if (!t.status && t.dueDate == today.addDays(1)) {
            messages.push_back(
                "⏰ Task due tomorrow: " + t.title
                );
        }
    }

    return messages;
}

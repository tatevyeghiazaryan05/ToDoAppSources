#include "taskmodel.h"

#include <QBrush>
#include <QColor>
#include <QDate>
#include <QVariant>

TaskModel::TaskModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db)
{
}

QVariant TaskModel::data(const QModelIndex &index, int role) const
{
    if (role != Qt::BackgroundRole) {
        return QSqlTableModel::data(index, role);
    }

    const int row = index.row();
    const int dueCol = 4;
    const int doneCol = 5;

    bool completed = QSqlTableModel::data(this->index(row, doneCol), Qt::DisplayRole).toInt() == 1;

    QVariant dueVar = QSqlTableModel::data(this->index(row, dueCol), Qt::DisplayRole);

    QDate dueDate;
    if (dueVar.canConvert<QDate>()) dueDate = dueVar.toDate();
    else dueDate = QDate::fromString(dueVar.toString(), "yyyy-MM-dd");

    bool overdue = (!completed && dueDate.isValid() && dueDate < QDate::currentDate());

    if (completed) return QBrush(QColor(230, 230, 230));
    if (overdue)   return QBrush(QColor(255, 210, 210));

    return QVariant();
}

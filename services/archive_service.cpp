#include "archive_service.h"
#include "todo_crud.h"

bool ArchiveService::archive(int id) {
    return TodoCrud::archiveTodo(id);
}

bool ArchiveService::restore(int id) {
    return TodoCrud::updateTodoStatus(id, false);
}

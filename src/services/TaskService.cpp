//
// Created by hhh on 2026/12/14.
//

#include "TaskService.h"

TaskService::TaskService() {

}

void TaskService::addTask(const Task &task) {
    m_tasks.append(task);
}
//删除任务
bool TaskService::removeTask(int index) {
    //判断任务的界限
    if (index<0 || index>=m_tasks.size()) {
        return false;
    }
    m_tasks.removeAt(index);
    return true;
}

bool TaskService::updateTask(int index, const Task &task) {
    if (index<0 || index>=m_tasks.size()) {
        return false;
    }
    m_tasks[index] = task;
    return true;
}

QList<Task> TaskService::getAllTasks() const {
    return m_tasks;
}

int TaskService::getTaskCount() const {
    return m_tasks.size();
}

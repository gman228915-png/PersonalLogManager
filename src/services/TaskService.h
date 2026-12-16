//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASKSERVICE_H
#define PROJECT_TASKSERVICE_H
#include <QList>
#include "models/Task.h"

class TaskService {
    public:
    TaskService();

    //添加任务
    void addTask(const Task& task);

    //删除任务
    bool removeTask(int index);

    //修改任务
    bool updateTask(int index, const Task& task);

    //获取全部任务
    QList<Task> getAllTasks() const;

    //获取任务数量
    int getTaskCount() const;
    private:
    QList<Task> m_tasks;
};


#endif //PROJECT_TASKSERVICE_H
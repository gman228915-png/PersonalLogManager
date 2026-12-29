//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASKREPOSITORY_H
#define PROJECT_TASKREPOSITORY_H

#include <QDate>
#include <QHash>
#include <QList>

#include "models/SubGoal.h"
#include "models/Task.h"

//日志仓储：logs 表的所有 SQL 都收在这里
//上层（TaskService）只处理业务规则，不直接拼 SQL
class TaskRepository {
public:
    TaskRepository() = default;

    //查询
    QList<Task> findAll() const;
    QList<Task> findByDate(const QDate &date) const;
    QList<Task> search(const QString &keyword, const QDate &from, const QDate &to) const;
    QHash<QDate, int> countByDate(const QDate &from, const QDate &to) const;
    bool findById(int id, Task *task) const;
    int count() const;
    int completedCount() const;

    //同一天内的下一个排序号
    int nextSortOrder(const QDate &date) const;

    //写入：id 由数据库自增分配，排序号追加到当天末尾
    int insert(const Task &task);
    bool update(const Task &task);
    bool removeById(int id);
    bool removeAll();
    bool removeByDate(const QDate &date);
    bool setCompleted(int id, bool completed);
    bool setUrgency(int id, Task::UrgencyColor color);
    bool setSortOrder(int id, int sortOrder);

    //按给定的 id 顺序整批写回排序号（内部用事务，避免半套顺序）
    bool applySortOrder(const QList<int> &orderedIds);

    //自动补建候选：开启了自动补建、周期为“每天”，且当天还没有关联日志的子目标
    QList<SubGoal> findDailyAutoLogSubGoals(const QDate &date) const;
};

#endif //PROJECT_TASKREPOSITORY_H

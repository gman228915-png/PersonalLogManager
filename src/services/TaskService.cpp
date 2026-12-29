//
// Created by hhh on 2026/12/14.
//

#include "TaskService.h"

#include <algorithm>
#include <limits>

#include "models/SubGoal.h"

namespace {
//未估算工时的日志排在已估算的后面
double workHoursKey(const Task &task) {
    return task.getEstimatedHours() > 0.0 ? task.getEstimatedHours()
                                          : std::numeric_limits<double>::max();
}

//自动排序雏形的比较规则（配合 std::stable_sort，相同条件时保持手工顺序）
bool autoSortLess(const Task &a, const Task &b) {
    //1.未完成排在已完成之前
    if (a.isCompleted() != b.isCompleted()) {
        return !a.isCompleted();
    }
    //2.有截止时间的排在没截止时间的前面，截止早的优先
    const bool aHasDue = a.getDueTime().isValid();
    const bool bHasDue = b.getDueTime().isValid();
    if (aHasDue != bHasDue) {
        return aHasDue;
    }
    if (aHasDue && a.getDueTime() != b.getDueTime()) {
        return a.getDueTime() < b.getDueTime();
    }
    //3.预计工时短的优先，先把小任务清掉
    return workHoursKey(a) < workHoursKey(b);
}
}

int TaskService::addTask(const Task &task) {
    return m_repository.insert(task);
}

bool TaskService::updateTask(const Task &task) {
    if (task.getId() <= 0) {
        return false;
    }
    Task oldTask;
    if (!m_repository.findById(task.getId(), &oldTask)) {
        return false;
    }
    //日期被改到另一天时，排到新日期的末尾，避免和原日期里的排序号冲突
    if (oldTask.getLogDate() != task.getLogDate()) {
        m_repository.setSortOrder(task.getId(), m_repository.nextSortOrder(task.getLogDate()));
    }
    return m_repository.update(task);
}

bool TaskService::removeTaskById(int id) {
    return m_repository.removeById(id);
}

bool TaskService::clearTasks() {
    return m_repository.removeAll();
}

bool TaskService::clearTasksByDate(const QDate &date) {
    return m_repository.removeByDate(date);
}

QList<Task> TaskService::getAllTasks() const {
    return m_repository.findAll();
}

QList<Task> TaskService::getTasksByDate(const QDate &date) const {
    return m_repository.findByDate(date);
}

QList<Task> TaskService::searchTasks(const QString &keyword, const QDate &from, const QDate &to) const {
    return m_repository.search(keyword, from, to);
}

QHash<QDate, int> TaskService::getCountsByDate(const QDate &from, const QDate &to) const {
    return m_repository.countByDate(from, to);
}

bool TaskService::getTaskById(int id, Task *task) const {
    return m_repository.findById(id, task);
}

int TaskService::getTaskCount() const {
    return m_repository.count();
}

int TaskService::getCompletedCount() const {
    return m_repository.completedCount();
}

bool TaskService::setCompletedById(int id, bool completed) {
    return m_repository.setCompleted(id, completed);
}

bool TaskService::setUrgencyColorById(int id, Task::UrgencyColor color) {
    return m_repository.setUrgency(id, color);
}

bool TaskService::moveTaskById(int id, int insertRow) {
    Task task;
    if (!getTaskById(id, &task)) {
        return false;
    }
    //先取当天顺序，移除自己后插到目标位置，再整体写回排序号
    const QList<Task> dayTasks = getTasksByDate(task.getLogDate());
    QList<int> orderedIds;
    orderedIds.reserve(dayTasks.size());
    for (const Task &item : dayTasks) {
        if (item.getId() != id) {
            orderedIds.append(item.getId());
        }
    }
    const int target = qBound(0, insertRow, orderedIds.size());
    orderedIds.insert(target, id);
    return reorderByIds(orderedIds);
}

bool TaskService::reorderByIds(const QList<int> &orderedIds) {
    return m_repository.applySortOrder(orderedIds);
}

QList<Task> TaskService::getAutoSortedTasksByDate(const QDate &date) const {
    QList<Task> tasks = m_repository.findByDate(date);
    std::stable_sort(tasks.begin(), tasks.end(), autoSortLess);
    return tasks;
}

bool TaskService::autoSortDate(const QDate &date) {
    const QList<Task> tasks = getAutoSortedTasksByDate(date);
    if (tasks.isEmpty()) {
        return false;
    }
    QList<int> orderedIds;
    orderedIds.reserve(tasks.size());
    for (const Task &task : tasks) {
        orderedIds.append(task.getId());
    }
    return m_repository.applySortOrder(orderedIds);
}

void TaskService::ensureAutoLogsForDate(const QDate &date, bool force) {
    if (!date.isValid()) {
        return;
    }
    //只给“今天”补建，翻看历史日期时不凭空生成记录
    if (date != QDate::currentDate()) {
        return;
    }
    if (!force && m_autoLogDates.contains(date)) {
        return;
    }
    m_autoLogDates.insert(date);

    const QList<SubGoal> pending = m_repository.findDailyAutoLogSubGoals(date);
    for (const SubGoal &subGoal : pending) {
        Task task(subGoal.getTitle());
        task.setLogDate(date);
        task.setSubGoalId(subGoal.getId());
        //一条日志直接代表当天的完整目标值，勾上就算当天达标
        task.setAmount(subGoal.getTargetValue());
        addTask(task);
    }
}

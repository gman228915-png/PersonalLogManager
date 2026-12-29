//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASKSERVICE_H
#define PROJECT_TASKSERVICE_H

#include <QDate>
#include <QHash>
#include <QList>
#include <QSet>

#include "models/Task.h"
#include "repositories/TaskRepository.h"

//日志服务：只管业务规则，所有 SQL 都委托给 TaskRepository
//数据全部落在 SQLite 的 logs 表里，进程退出不会丢失
class TaskService {
public:
    TaskService() = default;

    //新增一条日志（id 由数据库自增分配，排序号追加到当天末尾）
    //返回新日志 id，失败返回 0
    int addTask(const Task &task);

    //按 id 整体更新一条日志（标题/内容/日期/完成状态/紧迫程度/截止时间/工时）
    bool updateTask(const Task &task);

    //按 id 删除一条日志
    bool removeTaskById(int id);

    //清空所有日志
    bool clearTasks();

    //清空某一天的日志
    bool clearTasksByDate(const QDate &date);

    //全部日志：日期倒序，同一天按手动排序
    QList<Task> getAllTasks() const;

    //每日日志：某一天的全部记录（按手动排序）
    QList<Task> getTasksByDate(const QDate &date) const;

    //日志管理：关键字（标题或内容）+ 日期范围筛选，日期无效时不限制该端
    QList<Task> searchTasks(const QString &keyword, const QDate &from, const QDate &to) const;

    //按月统计：返回 [from, to] 区间内每天的日志条数，供月度方块图使用
    QHash<QDate, int> getCountsByDate(const QDate &from, const QDate &to) const;

    //按 id 取一条日志，成功返回 true
    bool getTaskById(int id, Task *task) const;

    //日志总条数
    int getTaskCount() const;

    //已完成的日志条数
    int getCompletedCount() const;

    //按 id 修改完成状态
    bool setCompletedById(int id, bool completed);

    //按 id 修改紧急程度颜色
    bool setUrgencyColorById(int id, Task::UrgencyColor color);

    //按 id 移动到“当天的第 insertRow 个位置”（0..当天条数）
    bool moveTaskById(int id, int insertRow);

    //按给定的 id 顺序重排（界面顺序 → 数据库排序号）
    bool reorderByIds(const QList<int> &orderedIds);

    //自动排序雏形：只计算不落库
    //规则：未完成优先 → 有截止时间的优先（早的在前）→ 预计工时短的优先 → 其余保持原有顺序
    QList<Task> getAutoSortedTasksByDate(const QDate &date) const;

    //按自动排序规则重排某一天，并把顺序写回数据库
    bool autoSortDate(const QDate &date);

    //为开启了“每天自动补建”的子目标补齐当天的日志
    //只在查看今天时生效，避免翻历史日期时凭空多出记录
    //force = true 用于刚新建/修改子目标后立即补建
    void ensureAutoLogsForDate(const QDate &date, bool force = false);

private:
    TaskRepository m_repository;
    //本次运行中已经补建过的日期，防止删掉自动日志后又被反复重建
    QSet<QDate> m_autoLogDates;
};

#endif //PROJECT_TASKSERVICE_H

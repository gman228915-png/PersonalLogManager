//
// Created by hhh on 2026/12/14.
//

#include "TaskRepository.h"

#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "database/DatabaseManager.h"

namespace {
//统一的查询列顺序，方便用下标取值
const char *kColumns =
    "id, title, content, log_date, completed, urgency, sub_goal_id, amount, due_time, estimated_hours";

//把一行查询结果转成 Task
Task taskFromQuery(const QSqlQuery &query) {
    Task task;
    task.setId(query.value(0).toInt());
    task.setTitle(query.value(1).toString());
    task.setDescription(query.value(2).toString());
    task.setLogDate(QDate::fromString(query.value(3).toString(), Qt::ISODate));
    task.setCompleted(query.value(4).toInt() != 0);
    task.setUrgencyColor(static_cast<Task::UrgencyColor>(query.value(5).toInt()));
    task.setSubGoalId(query.value(6).toInt());
    task.setAmount(query.value(7).toDouble());
    task.setDueTime(QDateTime::fromString(query.value(8).toString(), Qt::ISODate));
    task.setEstimatedHours(query.value(9).toDouble());
    return task;
}

//没打开数据库时返回无效连接，调用方直接返回空结果
QSqlDatabase openDatabase() {
    return DatabaseManager::instance().database();
}

//空字符串表示“没有设置”，转出来就是无效值
QString dateTimeToString(const QDateTime &dateTime) {
    return dateTime.isValid() ? dateTime.toString(Qt::ISODate) : QString("");
}
}

QList<Task> TaskRepository::findAll() const {
    QList<Task> tasks;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return tasks;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM logs ORDER BY log_date DESC, sort_order ASC, id ASC")
                            .arg(QString::fromLatin1(kColumns));
    if (!query.exec(sql)) {
        qWarning() << "查询全部日志失败：" << query.lastError().text();
        return tasks;
    }
    while (query.next()) {
        tasks.append(taskFromQuery(query));
    }
    return tasks;
}

QList<Task> TaskRepository::findByDate(const QDate &date) const {
    QList<Task> tasks;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || !date.isValid()) {
        return tasks;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM logs WHERE log_date = :log_date "
                                "ORDER BY sort_order ASC, id ASC")
                            .arg(QString::fromLatin1(kColumns));
    query.prepare(sql);
    query.bindValue(":log_date", date.toString(Qt::ISODate));
    if (!query.exec()) {
        qWarning() << "查询当天日志失败：" << query.lastError().text();
        return tasks;
    }
    while (query.next()) {
        tasks.append(taskFromQuery(query));
    }
    return tasks;
}

QList<Task> TaskRepository::search(const QString &keyword, const QDate &from, const QDate &to) const {
    QList<Task> tasks;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return tasks;
    }

    //按需拼接条件，关键字和日期范围都可以为空
    QString sql = QString("SELECT %1 FROM logs WHERE 1 = 1").arg(QString::fromLatin1(kColumns));
    const bool hasKeyword = !keyword.trimmed().isEmpty();
    const bool hasFrom = from.isValid();
    const bool hasTo = to.isValid();
    if (hasFrom) {
        sql += " AND log_date >= :from_date";
    }
    if (hasTo) {
        sql += " AND log_date <= :to_date";
    }
    if (hasKeyword) {
        //同名的占位符在部分驱动上不可复用，这里用两个名字
        sql += " AND (title LIKE :keyword_title OR content LIKE :keyword_content)";
    }
    sql += " ORDER BY log_date DESC, sort_order ASC, id ASC";

    QSqlQuery query(db);
    query.prepare(sql);
    if (hasFrom) {
        query.bindValue(":from_date", from.toString(Qt::ISODate));
    }
    if (hasTo) {
        query.bindValue(":to_date", to.toString(Qt::ISODate));
    }
    if (hasKeyword) {
        const QString pattern = QLatin1Char('%') + keyword.trimmed() + QLatin1Char('%');
        query.bindValue(":keyword_title", pattern);
        query.bindValue(":keyword_content", pattern);
    }
    if (!query.exec()) {
        qWarning() << "筛选日志失败：" << query.lastError().text();
        return tasks;
    }
    while (query.next()) {
        tasks.append(taskFromQuery(query));
    }
    return tasks;
}

QHash<QDate, int> TaskRepository::countByDate(const QDate &from, const QDate &to) const {
    QHash<QDate, int> counts;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || !from.isValid() || !to.isValid()) {
        return counts;
    }
    QSqlQuery query(db);
    query.prepare("SELECT log_date, COUNT(*) FROM logs "
                  "WHERE log_date >= :from_date AND log_date <= :to_date "
                  "GROUP BY log_date");
    query.bindValue(":from_date", from.toString(Qt::ISODate));
    query.bindValue(":to_date", to.toString(Qt::ISODate));
    if (!query.exec()) {
        qWarning() << "按月统计日志失败：" << query.lastError().text();
        return counts;
    }
    while (query.next()) {
        const QDate date = QDate::fromString(query.value(0).toString(), Qt::ISODate);
        if (date.isValid()) {
            counts.insert(date, query.value(1).toInt());
        }
    }
    return counts;
}

bool TaskRepository::findById(int id, Task *task) const {
    if (!task) {
        return false;
    }
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return false;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM logs WHERE id = :id")
                            .arg(QString::fromLatin1(kColumns));
    query.prepare(sql);
    query.bindValue(":id", id);
    if (!query.exec() || !query.next()) {
        return false;
    }
    *task = taskFromQuery(query);
    return true;
}

int TaskRepository::count() const {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return 0;
    }
    QSqlQuery query(db);
    if (query.exec("SELECT COUNT(*) FROM logs") && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int TaskRepository::completedCount() const {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return 0;
    }
    QSqlQuery query(db);
    if (query.exec("SELECT COUNT(*) FROM logs WHERE completed = 1") && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int TaskRepository::nextSortOrder(const QDate &date) const {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || !date.isValid()) {
        return 1;
    }
    QSqlQuery query(db);
    query.prepare("SELECT IFNULL(MAX(sort_order), 0) + 1 FROM logs WHERE log_date = :log_date");
    query.bindValue(":log_date", date.toString(Qt::ISODate));
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 1;
}

int TaskRepository::insert(const Task &task) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return 0;
    }
    const QDate date = task.getLogDate().isValid() ? task.getLogDate() : QDate::currentDate();

    QSqlQuery query(db);
    query.prepare("INSERT INTO logs (title, content, log_date, completed, urgency, sort_order, "
                  "sub_goal_id, amount, due_time, estimated_hours) "
                  "VALUES (:title, :content, :log_date, :completed, :urgency, :sort_order, "
                  ":sub_goal_id, :amount, :due_time, :estimated_hours)");
    query.bindValue(":title", task.getTitle());
    //QString() 是 null，直接绑定会变成 SQL NULL，撞上 content NOT NULL 约束
    query.bindValue(":content", task.getDescription().isNull() ? QString("") : task.getDescription());
    query.bindValue(":log_date", date.toString(Qt::ISODate));
    query.bindValue(":completed", task.isCompleted() ? 1 : 0);
    query.bindValue(":urgency", static_cast<int>(task.getUrgencyColor()));
    query.bindValue(":sort_order", nextSortOrder(date));
    query.bindValue(":sub_goal_id", task.getSubGoalId() > 0 ? QVariant(task.getSubGoalId()) : QVariant());
    query.bindValue(":amount", task.getAmount());
    query.bindValue(":due_time", dateTimeToString(task.getDueTime()));
    query.bindValue(":estimated_hours", task.getEstimatedHours());
    if (!query.exec()) {
        qWarning() << "新增日志失败：" << query.lastError().text();
        return 0;
    }
    return query.lastInsertId().toInt();
}

bool TaskRepository::update(const Task &task) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || task.getId() <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE logs SET title = :title, content = :content, log_date = :log_date, "
                  "completed = :completed, urgency = :urgency, sub_goal_id = :sub_goal_id, "
                  "amount = :amount, due_time = :due_time, estimated_hours = :estimated_hours "
                  "WHERE id = :id");
    query.bindValue(":title", task.getTitle());
    query.bindValue(":content", task.getDescription().isNull() ? QString("") : task.getDescription());
    query.bindValue(":log_date", task.getLogDate().toString(Qt::ISODate));
    query.bindValue(":completed", task.isCompleted() ? 1 : 0);
    query.bindValue(":urgency", static_cast<int>(task.getUrgencyColor()));
    query.bindValue(":sub_goal_id", task.getSubGoalId() > 0 ? QVariant(task.getSubGoalId()) : QVariant());
    query.bindValue(":amount", task.getAmount());
    query.bindValue(":due_time", dateTimeToString(task.getDueTime()));
    query.bindValue(":estimated_hours", task.getEstimatedHours());
    query.bindValue(":id", task.getId());
    if (!query.exec()) {
        qWarning() << "更新日志失败：" << query.lastError().text();
        return false;
    }
    return true;
}

bool TaskRepository::removeById(int id) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || id <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("DELETE FROM logs WHERE id = :id");
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "删除日志失败：" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool TaskRepository::removeAll() {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return false;
    }
    QSqlQuery query(db);
    if (!query.exec("DELETE FROM logs")) {
        qWarning() << "清空日志失败：" << query.lastError().text();
        return false;
    }
    return true;
}

bool TaskRepository::removeByDate(const QDate &date) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || !date.isValid()) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("DELETE FROM logs WHERE log_date = :log_date");
    query.bindValue(":log_date", date.toString(Qt::ISODate));
    if (!query.exec()) {
        qWarning() << "清空当天日志失败：" << query.lastError().text();
        return false;
    }
    return true;
}

bool TaskRepository::setCompleted(int id, bool completed) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || id <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE logs SET completed = :completed WHERE id = :id");
    query.bindValue(":completed", completed ? 1 : 0);
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "更新完成状态失败：" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool TaskRepository::setUrgency(int id, Task::UrgencyColor color) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || id <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE logs SET urgency = :urgency WHERE id = :id");
    query.bindValue(":urgency", static_cast<int>(color));
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "更新紧急程度失败：" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool TaskRepository::setSortOrder(int id, int sortOrder) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || id <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE logs SET sort_order = :sort_order WHERE id = :id");
    query.bindValue(":sort_order", sortOrder);
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "调整排序号失败：" << query.lastError().text();
        return false;
    }
    return true;
}

bool TaskRepository::applySortOrder(const QList<int> &orderedIds) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || orderedIds.isEmpty()) {
        return false;
    }
    //整批更新放在一个事务里，避免中途失败留下半套顺序
    if (!db.transaction()) {
        qWarning() << "开启事务失败：" << db.lastError().text();
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE logs SET sort_order = :sort_order WHERE id = :id");
    for (int order = 0; order < orderedIds.size(); ++order) {
        query.bindValue(":sort_order", order + 1);
        query.bindValue(":id", orderedIds.at(order));
        if (!query.exec()) {
            qWarning() << "保存排序失败：" << query.lastError().text();
            db.rollback();
            return false;
        }
    }
    if (!db.commit()) {
        qWarning() << "提交排序失败：" << db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

QList<SubGoal> TaskRepository::findDailyAutoLogSubGoals(const QDate &date) const {
    QList<SubGoal> subGoals;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || !date.isValid()) {
        return subGoals;
    }
    QSqlQuery query(db);
    query.prepare("SELECT s.id, s.goal_id, s.title, s.period, s.target_value, s.unit "
                  "FROM sub_goals s "
                  "WHERE s.auto_log = 1 AND s.period = :daily "
                  "AND NOT EXISTS (SELECT 1 FROM logs l "
                  "                WHERE l.sub_goal_id = s.id AND l.log_date = :log_date) "
                  "ORDER BY s.goal_id ASC, s.sort_order ASC, s.id ASC");
    query.bindValue(":daily", static_cast<int>(SubGoal::Period::Daily));
    query.bindValue(":log_date", date.toString(Qt::ISODate));
    if (!query.exec()) {
        qWarning() << "查找自动补建子目标失败：" << query.lastError().text();
        return subGoals;
    }
    while (query.next()) {
        SubGoal subGoal;
        subGoal.setId(query.value(0).toInt());
        subGoal.setGoalId(query.value(1).toInt());
        subGoal.setTitle(query.value(2).toString());
        subGoal.setPeriod(static_cast<SubGoal::Period>(query.value(3).toInt()));
        subGoal.setTargetValue(query.value(4).toDouble());
        subGoal.setUnit(query.value(5).toString());
        subGoals.append(subGoal);
    }
    return subGoals;
}

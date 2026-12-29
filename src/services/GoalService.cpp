//
// Created by hhh on 2026/12/21.
//

#include "GoalService.h"

#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QtGlobal>

#include "database/DatabaseManager.h"

namespace {
//统一的查询列顺序，方便用下标取值
const char *kGoalColumns = "id, title, description, importance, status, target_date, sort_order";
const char *kSubGoalColumns =
    "id, goal_id, title, period, target_value, unit, auto_log, sort_order";

Goal goalFromQuery(const QSqlQuery &query) {
    Goal goal;
    goal.setId(query.value(0).toInt());
    goal.setTitle(query.value(1).toString());
    goal.setDescription(query.value(2).toString());
    goal.setImportance(query.value(3).toInt());
    goal.setStatus(static_cast<Goal::Status>(query.value(4).toInt()));
    //没有截止日时库里存空串，转出来就是无效日期
    goal.setTargetDate(QDate::fromString(query.value(5).toString(), Qt::ISODate));
    goal.setSortOrder(query.value(6).toInt());
    return goal;
}

SubGoal subGoalFromQuery(const QSqlQuery &query) {
    SubGoal subGoal;
    subGoal.setId(query.value(0).toInt());
    subGoal.setGoalId(query.value(1).toInt());
    subGoal.setTitle(query.value(2).toString());
    subGoal.setPeriod(static_cast<SubGoal::Period>(query.value(3).toInt()));
    subGoal.setTargetValue(query.value(4).toDouble());
    subGoal.setUnit(query.value(5).toString());
    subGoal.setAutoLog(query.value(6).toInt() != 0);
    subGoal.setSortOrder(query.value(7).toInt());
    return subGoal;
}

QSqlDatabase openDatabase() {
    return DatabaseManager::instance().database();
}
}

int GoalService::addGoal(const Goal &goal) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return 0;
    }
    QSqlQuery orderQuery(db);
    int sortOrder = 1;
    if (orderQuery.exec("SELECT IFNULL(MAX(sort_order), 0) + 1 FROM goals") && orderQuery.next()) {
        sortOrder = orderQuery.value(0).toInt();
    }

    QSqlQuery query(db);
    query.prepare("INSERT INTO goals (title, description, importance, status, target_date, sort_order) "
                  "VALUES (:title, :description, :importance, :status, :target_date, :sort_order)");
    query.bindValue(":title", goal.getTitle());
    query.bindValue(":description", goal.getDescription().isNull() ? QString("") : goal.getDescription());
    query.bindValue(":importance", goal.getImportance());
    query.bindValue(":status", static_cast<int>(goal.getStatus()));
    query.bindValue(":target_date", goal.getTargetDate().isValid()
                                        ? goal.getTargetDate().toString(Qt::ISODate)
                                        : QString(""));
    query.bindValue(":sort_order", sortOrder);
    if (!query.exec()) {
        qWarning() << "新增目标失败：" << query.lastError().text();
        return 0;
    }
    return query.lastInsertId().toInt();
}

bool GoalService::updateGoal(const Goal &goal) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || goal.getId() <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE goals SET title = :title, description = :description, "
                  "importance = :importance, status = :status, target_date = :target_date "
                  "WHERE id = :id");
    query.bindValue(":title", goal.getTitle());
    query.bindValue(":description", goal.getDescription().isNull() ? QString("") : goal.getDescription());
    query.bindValue(":importance", goal.getImportance());
    query.bindValue(":status", static_cast<int>(goal.getStatus()));
    query.bindValue(":target_date", goal.getTargetDate().isValid()
                                        ? goal.getTargetDate().toString(Qt::ISODate)
                                        : QString(""));
    query.bindValue(":id", goal.getId());
    if (!query.exec()) {
        qWarning() << "更新目标失败：" << query.lastError().text();
        return false;
    }
    return true;
}

bool GoalService::removeGoalById(int id) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || id <= 0) {
        return false;
    }
    //子目标靠外键 ON DELETE CASCADE 一起删，日志靠 ON DELETE SET NULL 保住
    QSqlQuery query(db);
    query.prepare("DELETE FROM goals WHERE id = :id");
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "删除目标失败：" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

QList<Goal> GoalService::getAllGoals() const {
    QList<Goal> goals;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return goals;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM goals "
                                "ORDER BY status ASC, importance DESC, sort_order ASC, id ASC")
                            .arg(QString::fromLatin1(kGoalColumns));
    if (!query.exec(sql)) {
        qWarning() << "查询目标失败：" << query.lastError().text();
        return goals;
    }
    while (query.next()) {
        goals.append(goalFromQuery(query));
    }
    return goals;
}

bool GoalService::getGoalById(int id, Goal *goal) const {
    if (!goal) {
        return false;
    }
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return false;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM goals WHERE id = :id")
                            .arg(QString::fromLatin1(kGoalColumns));
    query.prepare(sql);
    query.bindValue(":id", id);
    if (!query.exec() || !query.next()) {
        return false;
    }
    *goal = goalFromQuery(query);
    return true;
}

int GoalService::getActiveGoalCount() const {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return 0;
    }
    QSqlQuery query(db);
    if (query.exec("SELECT COUNT(*) FROM goals WHERE status = 0") && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int GoalService::addSubGoal(const SubGoal &subGoal) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || subGoal.getGoalId() <= 0) {
        return 0;
    }
    QSqlQuery orderQuery(db);
    int sortOrder = 1;
    orderQuery.prepare("SELECT IFNULL(MAX(sort_order), 0) + 1 FROM sub_goals WHERE goal_id = :goal_id");
    orderQuery.bindValue(":goal_id", subGoal.getGoalId());
    if (orderQuery.exec() && orderQuery.next()) {
        sortOrder = orderQuery.value(0).toInt();
    }

    QSqlQuery query(db);
    query.prepare("INSERT INTO sub_goals (goal_id, title, period, target_value, unit, auto_log, sort_order) "
                  "VALUES (:goal_id, :title, :period, :target_value, :unit, :auto_log, :sort_order)");
    query.bindValue(":goal_id", subGoal.getGoalId());
    query.bindValue(":title", subGoal.getTitle());
    query.bindValue(":period", static_cast<int>(subGoal.getPeriod()));
    query.bindValue(":target_value", subGoal.getTargetValue());
    query.bindValue(":unit", subGoal.getUnit());
    query.bindValue(":auto_log", subGoal.isAutoLog() ? 1 : 0);
    query.bindValue(":sort_order", sortOrder);
    if (!query.exec()) {
        qWarning() << "新增子目标失败：" << query.lastError().text();
        return 0;
    }
    return query.lastInsertId().toInt();
}

bool GoalService::updateSubGoal(const SubGoal &subGoal) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || subGoal.getId() <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE sub_goals SET title = :title, period = :period, "
                  "target_value = :target_value, unit = :unit, auto_log = :auto_log "
                  "WHERE id = :id");
    query.bindValue(":title", subGoal.getTitle());
    query.bindValue(":period", static_cast<int>(subGoal.getPeriod()));
    query.bindValue(":target_value", subGoal.getTargetValue());
    query.bindValue(":unit", subGoal.getUnit());
    query.bindValue(":auto_log", subGoal.isAutoLog() ? 1 : 0);
    query.bindValue(":id", subGoal.getId());
    if (!query.exec()) {
        qWarning() << "更新子目标失败：" << query.lastError().text();
        return false;
    }
    return true;
}

bool GoalService::removeSubGoalById(int id) {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || id <= 0) {
        return false;
    }
    QSqlQuery query(db);
    query.prepare("DELETE FROM sub_goals WHERE id = :id");
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "删除子目标失败：" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

QList<SubGoal> GoalService::getSubGoalsByGoal(int goalId) const {
    QList<SubGoal> subGoals;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || goalId <= 0) {
        return subGoals;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM sub_goals WHERE goal_id = :goal_id "
                                "ORDER BY sort_order ASC, id ASC")
                            .arg(QString::fromLatin1(kSubGoalColumns));
    query.prepare(sql);
    query.bindValue(":goal_id", goalId);
    if (!query.exec()) {
        qWarning() << "查询子目标失败：" << query.lastError().text();
        return subGoals;
    }
    while (query.next()) {
        subGoals.append(subGoalFromQuery(query));
    }
    return subGoals;
}

QList<SubGoal> GoalService::getAllSubGoals() const {
    QList<SubGoal> subGoals;
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return subGoals;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM sub_goals ORDER BY goal_id ASC, sort_order ASC, id ASC")
                            .arg(QString::fromLatin1(kSubGoalColumns));
    if (!query.exec(sql)) {
        qWarning() << "查询全部子目标失败：" << query.lastError().text();
        return subGoals;
    }
    while (query.next()) {
        subGoals.append(subGoalFromQuery(query));
    }
    return subGoals;
}

bool GoalService::getSubGoalById(int id, SubGoal *subGoal) const {
    if (!subGoal) {
        return false;
    }
    QSqlDatabase db = openDatabase();
    if (!db.isOpen()) {
        return false;
    }
    QSqlQuery query(db);
    const QString sql = QString("SELECT %1 FROM sub_goals WHERE id = :id")
                            .arg(QString::fromLatin1(kSubGoalColumns));
    query.prepare(sql);
    query.bindValue(":id", id);
    if (!query.exec() || !query.next()) {
        return false;
    }
    *subGoal = subGoalFromQuery(query);
    return true;
}

double GoalService::getSubGoalCompleted(const SubGoal &subGoal, const QDate &today) const {
    QSqlDatabase db = openDatabase();
    if (!db.isOpen() || subGoal.getId() <= 0) {
        return 0.0;
    }
    QDate from;
    QDate to;
    SubGoal::periodRange(subGoal.getPeriod(), today, &from, &to);

    QString sql = "SELECT IFNULL(SUM(amount), 0) FROM logs "
                  "WHERE completed = 1 AND sub_goal_id = :sub_goal_id";
    if (from.isValid() && to.isValid()) {
        sql += " AND log_date >= :from_date AND log_date <= :to_date";
    }
    QSqlQuery query(db);
    query.prepare(sql);
    query.bindValue(":sub_goal_id", subGoal.getId());
    if (from.isValid() && to.isValid()) {
        query.bindValue(":from_date", from.toString(Qt::ISODate));
        query.bindValue(":to_date", to.toString(Qt::ISODate));
    }
    if (!query.exec() || !query.next()) {
        qWarning() << "统计子目标进度失败：" << query.lastError().text();
        return 0.0;
    }
    return query.value(0).toDouble();
}

double GoalService::getSubGoalProgress(const SubGoal &subGoal, const QDate &today) const {
    const double target = subGoal.getTargetValue();
    if (target <= 0.0) {
        return 0.0;
    }
    const double done = getSubGoalCompleted(subGoal, today);
    return qBound(0.0, done / target, 1.0);
}

double GoalService::getGoalProgress(int goalId, const QDate &today) const {
    const QList<SubGoal> subGoals = getSubGoalsByGoal(goalId);
    if (subGoals.isEmpty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (const SubGoal &subGoal : subGoals) {
        sum += getSubGoalProgress(subGoal, today);
    }
    return sum / subGoals.size();
}

bool GoalService::getTopPriorityGoal(Goal *goal, double *progress) const {
    if (!goal) {
        return false;
    }
    const QList<Goal> goals = getAllGoals();
    const QDate today = QDate::currentDate();
    bool found = false;
    double bestScore = -1.0;
    Goal bestGoal;
    double bestProgress = 0.0;
    for (const Goal &item : goals) {
        if (item.getStatus() != Goal::Status::Active) {
            continue;
        }
        //没有子目标的目标没有可执行的动作，不参与推荐
        if (getSubGoalsByGoal(item.getId()).isEmpty()) {
            continue;
        }
        const double itemProgress = getGoalProgress(item.getId(), today);
        //重要性决定注意力，进度越低越该补，两者相乘得到推荐分
        const double score = item.getImportance() * (1.0 - itemProgress);
        if (score > bestScore) {
            bestScore = score;
            bestGoal = item;
            bestProgress = itemProgress;
            found = true;
        }
    }
    if (found) {
        *goal = bestGoal;
        if (progress) {
            *progress = bestProgress;
        }
    }
    return found;
}

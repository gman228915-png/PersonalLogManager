//
// Created by hhh on 2026/12/21.
//

#include "SubGoal.h"

#include <QtGlobal>

SubGoal::SubGoal(int goalId, const QString &title)
    : m_goalId(goalId)
    , m_title(title) {
}

int SubGoal::getId() const {
    return m_id;
}

void SubGoal::setId(int id) {
    m_id = id;
}

int SubGoal::getGoalId() const {
    return m_goalId;
}

void SubGoal::setGoalId(int goalId) {
    m_goalId = goalId;
}

QString SubGoal::getTitle() const {
    return m_title;
}

void SubGoal::setTitle(const QString &title) {
    m_title = title;
}

SubGoal::Period SubGoal::getPeriod() const {
    return m_period;
}

void SubGoal::setPeriod(Period period) {
    m_period = period;
}

double SubGoal::getTargetValue() const {
    return m_targetValue;
}

void SubGoal::setTargetValue(double targetValue) {
    //目标值小于等于 0 会让进度除零，这里兜底成 1
    m_targetValue = targetValue > 0.0 ? targetValue : 1.0;
}

QString SubGoal::getUnit() const {
    return m_unit;
}

void SubGoal::setUnit(const QString &unit) {
    m_unit = unit.trimmed().isEmpty() ? QStringLiteral("次") : unit.trimmed();
}

bool SubGoal::isAutoLog() const {
    return m_autoLog;
}

void SubGoal::setAutoLog(bool autoLog) {
    m_autoLog = autoLog;
}

int SubGoal::getSortOrder() const {
    return m_sortOrder;
}

void SubGoal::setSortOrder(int sortOrder) {
    m_sortOrder = sortOrder;
}

QString SubGoal::periodName(Period period) {
    switch (period) {
        case Period::Daily:  return QStringLiteral("每天");
        case Period::Weekly: return QStringLiteral("每周");
        case Period::Total:  return QStringLiteral("累计");
    }
    return QStringLiteral("每天");
}

void SubGoal::periodRange(Period period, const QDate &today, QDate *from, QDate *to) {
    if (from) {
        *from = QDate();
    }
    if (to) {
        *to = QDate();
    }
    if (!today.isValid()) {
        return;
    }
    switch (period) {
        case Period::Daily:
            if (from) {
                *from = today;
            }
            if (to) {
                *to = today;
            }
            break;
        case Period::Weekly: {
            //周一为一周起点，和日志页的星期表头保持一致
            const QDate monday = today.addDays(1 - today.dayOfWeek());
            if (from) {
                *from = monday;
            }
            if (to) {
                *to = monday.addDays(6);
            }
            break;
        }
        case Period::Total:
            //累计型不限制日期区间
            break;
    }
}

QString SubGoal::formatValue(double value) {
    //整数值不显示小数点，避免出现 15.0/15.0 这种读起来别扭的进度
    if (qFuzzyCompare(value + 1.0, static_cast<double>(qRound(value)) + 1.0)) {
        return QString::number(qRound(value));
    }
    return QString::number(value, 'f', 1);
}

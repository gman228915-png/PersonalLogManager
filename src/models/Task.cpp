//
// Created by hhh on 2026/12/15.
//

#include "Task.h"

//默认构造：其余成员默认值在 Task.h 中已给出，这里只补一个“今天”的日期
Task::Task()
    : m_logDate(QDate::currentDate()) {
}

//带参数的构造函数：颜色参数必须落到成员上，不能丢弃
Task::Task(const QString &title,
           const QString &description,
           UrgencyColor urgencyColor)
    : m_title(title)
    , m_description(description)
    , m_completed(false)
    , m_urgencyColor(urgencyColor)
    , m_logDate(QDate::currentDate()) {
}

int Task::getId() const {
    return m_id;
}

void Task::setId(int id) {
    m_id = id;
}

QString Task::getTitle() const {
    return m_title;
}

void Task::setTitle(const QString &title) {
    m_title = title;
}

QString Task::getDescription() const {
    return m_description;
}

void Task::setDescription(const QString &description) {
    m_description = description;
}

bool Task::isCompleted() const {
    return m_completed;
}

void Task::setCompleted(bool completed) {
    m_completed = completed;
}

Task::UrgencyColor Task::getUrgencyColor() const {
    return m_urgencyColor;
}

void Task::setUrgencyColor(UrgencyColor urgencyColor) {
    m_urgencyColor = urgencyColor;
}

QDate Task::getLogDate() const {
    return m_logDate;
}

void Task::setLogDate(const QDate &logDate) {
    m_logDate = logDate;
}

int Task::getSubGoalId() const {
    return m_subGoalId;
}

void Task::setSubGoalId(int subGoalId) {
    m_subGoalId = subGoalId;
}

double Task::getAmount() const {
    return m_amount;
}

void Task::setAmount(double amount) {
    //数值不允许为负，负贡献会把子目标进度算反
    m_amount = amount > 0.0 ? amount : 0.0;
}

QDateTime Task::getDueTime() const {
    return m_dueTime;
}

void Task::setDueTime(const QDateTime &dueTime) {
    m_dueTime = dueTime;
}

double Task::getEstimatedHours() const {
    return m_estimatedHours;
}

void Task::setEstimatedHours(double estimatedHours) {
    //工时不允许为负，0 表示没估算
    m_estimatedHours = estimatedHours > 0.0 ? estimatedHours : 0.0;
}

bool Task::isOverdue(const QDateTime &now) const {
    return !m_completed && m_dueTime.isValid() && m_dueTime < now;
}

bool Task::hasColor() const {
    return m_urgencyColor != UrgencyColor::None;
}

QString Task::getColorHex() const {
    switch (m_urgencyColor) {
        case UrgencyColor::Red:    return QStringLiteral("#E53935");
        case UrgencyColor::Orange: return QStringLiteral("#FB8C00");
        case UrgencyColor::Yellow: return QStringLiteral("#FDD835");
        case UrgencyColor::Green:  return QStringLiteral("#43A047");
        case UrgencyColor::Gray:   return QStringLiteral("#9E9E9E");
        case UrgencyColor::None:   return QString();
    }
    return QString();
}

QString Task::getColorName() const {
    switch (m_urgencyColor) {
        case UrgencyColor::Red:    return QStringLiteral("红色");
        case UrgencyColor::Orange: return QStringLiteral("橙色");
        case UrgencyColor::Yellow: return QStringLiteral("黄色");
        case UrgencyColor::Green:  return QStringLiteral("绿色");
        case UrgencyColor::Gray:   return QStringLiteral("灰色");
        case UrgencyColor::None:   return QString();
    }
    return QString();
}

//排序号 → 颜色：第 0 条最高（红），越往下优先级越低
Task::UrgencyColor Task::urgencyForRank(int rank) {
    switch (rank) {
        case 0:  return UrgencyColor::Red;
        case 1:  return UrgencyColor::Orange;
        case 2:  return UrgencyColor::Yellow;
        case 3:  return UrgencyColor::Green;
        default: return UrgencyColor::Gray;
    }
}

QString Task::colorHexForRank(int rank) {
    Task task;
    task.setUrgencyColor(urgencyForRank(rank));
    return task.getColorHex();
}

QString Task::colorNameForRank(int rank) {
    switch (urgencyForRank(rank)) {
        case UrgencyColor::Red:    return QStringLiteral("高（红）");
        case UrgencyColor::Orange: return QStringLiteral("较高（橙）");
        case UrgencyColor::Yellow: return QStringLiteral("中（黄）");
        case UrgencyColor::Green:  return QStringLiteral("较低（绿）");
        default:                   return QStringLiteral("低（灰）");
    }
}

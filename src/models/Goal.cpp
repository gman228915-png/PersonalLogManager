//
// Created by hhh on 2026/12/21.
//

#include "Goal.h"

#include <QtGlobal>

Goal::Goal(const QString &title, int importance)
    : m_title(title)
    , m_importance(qBound(1, importance, 5)) {
}

int Goal::getId() const {
    return m_id;
}

void Goal::setId(int id) {
    m_id = id;
}

QString Goal::getTitle() const {
    return m_title;
}

void Goal::setTitle(const QString &title) {
    m_title = title;
}

QString Goal::getDescription() const {
    return m_description;
}

void Goal::setDescription(const QString &description) {
    m_description = description;
}

int Goal::getImportance() const {
    return m_importance;
}

void Goal::setImportance(int importance) {
    //越界值一律夹到合法区间，数据库里不出现 0 或 9 这种数
    m_importance = qBound(1, importance, 5);
}

Goal::Status Goal::getStatus() const {
    return m_status;
}

void Goal::setStatus(Status status) {
    m_status = status;
}

QDate Goal::getTargetDate() const {
    return m_targetDate;
}

void Goal::setTargetDate(const QDate &targetDate) {
    m_targetDate = targetDate;
}

int Goal::getSortOrder() const {
    return m_sortOrder;
}

void Goal::setSortOrder(int sortOrder) {
    m_sortOrder = sortOrder;
}

QString Goal::importanceName(int importance) {
    switch (qBound(1, importance, 5)) {
        case 1:  return QStringLiteral("可选");
        case 2:  return QStringLiteral("一般");
        case 3:  return QStringLiteral("重要");
        case 4:  return QStringLiteral("很重要");
        default: return QStringLiteral("核心");
    }
}

QString Goal::statusName(Status status) {
    switch (status) {
        case Status::Active:    return QStringLiteral("进行中");
        case Status::Achieved:  return QStringLiteral("已达成");
        case Status::Abandoned: return QStringLiteral("已放弃");
    }
    return QStringLiteral("进行中");
}

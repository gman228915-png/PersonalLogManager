//
// Created by hhh on 2026/12/15.
//
#include "Task.h"

Task::Task():m_completed(false) {

}

//带参数的构造函数
Task::Task(const QString &title,
    const QString &description):m_title(title)
        ,m_description(description),m_completed(false){

}

//获取状态
QString Task::getTitle() const {
    return m_title;
}


void Task::setTitle(const QString &title) {
    m_title = title;
}

QString Task::getDescription() const {
    return m_description;
}

void Task::setDescrption(const QString &description) {
    m_description = description;
}

bool Task::isCompleted() const {
    return m_completed;
}

void Task::setCompleted(bool completed) {
    m_completed = completed;
}




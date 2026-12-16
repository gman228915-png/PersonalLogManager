//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASK_H
#define PROJECT_TASK_H
#include <QString>
class Task {
    public:
    //构造函数
    Task();
    //构造带参的函数
    Task(const QString &title,
        const QString &description);

    //获取任务名称
    QString getTitle() const;

    //设置任务名称
    void setTitle(const QString &title);

    //获取任务描述
    QString getDescription() const;

    //设置任务概述
    void setDescrption(const QString &description);

    //获取任务完成状态
    bool isCompleted() const;

    //设置任务完成状态
    void setCompleted(bool completed);
    private:
    QString m_title;
    QString m_description;
    bool m_completed;

};

#endif //PROJECT_TASK_H
//
// Created by hhh on 2026/12/15.
//

#ifndef PROJECT_LOG_H
#define PROJECT_LOG_H

#include <QString>
#include <QDateTime>

//日志数据结构：一条任务日志的详细信息（与 Task 不同）
struct Log {
    int id = 0;             //日志唯一编号
    QString title;          //日志标题
    QString content;        //日志内容
    QDateTime createTime;   //创建时间
    bool completed = false; //是否完成
};

#endif //PROJECT_LOG_H

//
// Created by hhh on 2026/12/15.
//

#ifndef PROJECT_LOG_H
#define PROJECT_LOG_H
#include <QString>
#include <QDataTime>



//日志数据结构
struct Log {
    int id = 0;         //日志唯一编号
    QString title;          //日志标题
    QString text;           //日志内容
    QString content;        //日志内容
    QDateTime createTime;   //创建时间
    bool completed = false; //是否完成

};
#endif //PROJECT_LOG_H
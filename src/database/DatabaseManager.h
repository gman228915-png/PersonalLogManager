//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_DATABASEMANAGER_H
#define PROJECT_DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>

//数据库单例：整个程序只打开一份 SQLite 连接，并负责建表
class DatabaseManager {
public:
    //全局唯一实例
    static DatabaseManager &instance();

    //打开数据库（默认放在可执行文件同目录），已经打开时直接返回 true
    bool open(const QString &dbPath = QString());

    void close();

    //给服务层使用：拿到当前连接
    QSqlDatabase database() const;

    //数据库文件完整路径
    QString dbPath() const;

private:
    DatabaseManager() = default;
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    //建表：logs 表存每日日志，字段与 Task 一一对应
    bool createTables();

    QString m_dbPath;
    bool m_opened = false;
};

#endif //PROJECT_DATABASEMANAGER_H

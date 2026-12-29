//
// Created by hhh on 2026/12/14.
//

#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

namespace {
//连接名：QSqlDatabase 用名字管理连接，单独命名避免和默认连接冲突
const char *kConnectionName = "person_manager";

//SQLite 没有 ADD COLUMN IF NOT EXISTS，先查表结构再决定是否补列
//旧版本数据库升级时靠它补齐新字段，不丢已有日志
bool ensureColumn(const QSqlDatabase &db, const QString &table,
                  const QString &column, const QString &definition) {
    QSqlQuery info(db);
    if (!info.exec(QString("PRAGMA table_info(%1)").arg(table))) {
        qWarning() << "读取表结构失败：" << info.lastError().text();
        return false;
    }
    while (info.next()) {
        if (info.value(1).toString() == column) {
            return true;
        }
    }
    QSqlQuery alter(db);
    if (!alter.exec(QString("ALTER TABLE %1 ADD COLUMN %2 %3").arg(table, column, definition))) {
        qWarning() << "补充字段失败：" << alter.lastError().text();
        return false;
    }
    return true;
}
}

DatabaseManager &DatabaseManager::instance() {
    static DatabaseManager manager;
    return manager;
}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open(const QString &dbPath) {
    if (m_opened) {
        return true;
    }
    //默认数据库文件放在 exe 同目录，方便直接查看和备份
    const QString path = dbPath.isEmpty()
                             ? QDir(QCoreApplication::applicationDirPath()).filePath("person_manager.db")
                             : dbPath;
    QDir().mkpath(QFileInfo(path).absolutePath());

    QSqlDatabase db = QSqlDatabase::contains(kConnectionName)
                          ? QSqlDatabase::database(kConnectionName)
                          : QSqlDatabase::addDatabase("QSQLITE", kConnectionName);
    db.setDatabaseName(path);
    if (!db.open()) {
        qWarning() << "打开数据库失败：" << db.lastError().text();
        return false;
    }
    //外键约束默认是关的，不开的话删除目标不会自动断开关联/级联删除
    {
        QSqlQuery pragma(db);
        if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
            qWarning() << "开启外键约束失败：" << pragma.lastError().text();
        }
    }
    m_opened = true;
    m_dbPath = path;
    return createTables();
}

void DatabaseManager::close() {
    if (!m_opened) {
        return;
    }
    //先关掉连接再移除，否则 Qt 会警告连接仍在使用
    {
        QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(kConnectionName);
    m_opened = false;
}

QSqlDatabase DatabaseManager::database() const {
    return QSqlDatabase::database(kConnectionName, false);
}

QString DatabaseManager::dbPath() const {
    return m_dbPath;
}

bool DatabaseManager::createTables() {
    QSqlQuery query(database());

    //日志表：一条记录 = 某一天的一条日志
    //sort_order 用于同一天内的手动排序，log_date 用 yyyy-MM-dd 文本，方便按字符串比较
    const QString createLogs = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS logs ("
        "    id         INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    title      TEXT    NOT NULL,"
        "    content    TEXT    NOT NULL DEFAULT '',"
        "    log_date   TEXT    NOT NULL,"
        "    completed  INTEGER NOT NULL DEFAULT 0,"
        "    urgency    INTEGER NOT NULL DEFAULT 0,"
        "    sort_order INTEGER NOT NULL DEFAULT 0,"
        "    due_time   TEXT    NOT NULL DEFAULT '',"
        "    estimated_hours REAL NOT NULL DEFAULT 0"
        ")");
    if (!query.exec(createLogs)) {
        qWarning() << "创建 logs 表失败：" << query.lastError().text();
        return false;
    }
    if (!query.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_logs_date ON logs(log_date)"))) {
        qWarning() << "创建日志日期索引失败：" << query.lastError().text();
        return false;
    }

    //长期目标表：只存方向、重要性和截止日，进度由子目标聚合得到
    const QString createGoals = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS goals ("
        "    id          INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    title       TEXT    NOT NULL,"
        "    description TEXT    NOT NULL DEFAULT '',"
        "    importance  INTEGER NOT NULL DEFAULT 3,"
        "    status      INTEGER NOT NULL DEFAULT 0,"
        "    target_date TEXT,"
        "    sort_order  INTEGER NOT NULL DEFAULT 0"
        ")");
    if (!query.exec(createGoals)) {
        qWarning() << "创建 goals 表失败：" << query.lastError().text();
        return false;
    }

    //子目标表：一个目标下的可度量规则，只能属于一个目标
    //period：0 每天 / 1 每周 / 2 累计；auto_log：当天缺日志时是否自动补一条
    const QString createSubGoals = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS sub_goals ("
        "    id           INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    goal_id      INTEGER NOT NULL REFERENCES goals(id) ON DELETE CASCADE,"
        "    title        TEXT    NOT NULL,"
        "    period       INTEGER NOT NULL DEFAULT 0,"
        "    target_value REAL    NOT NULL DEFAULT 1,"
        "    unit         TEXT    NOT NULL DEFAULT '次',"
        "    auto_log     INTEGER NOT NULL DEFAULT 0,"
        "    sort_order   INTEGER NOT NULL DEFAULT 0"
        ")");
    if (!query.exec(createSubGoals)) {
        qWarning() << "创建 sub_goals 表失败：" << query.lastError().text();
        return false;
    }
    if (!query.exec(QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_sub_goals_goal ON sub_goals(goal_id)"))) {
        qWarning() << "创建子目标索引失败：" << query.lastError().text();
        return false;
    }

    //日志挂到子目标上：删子目标只断开关联，历史日志保留
    if (!ensureColumn(database(), "logs", "sub_goal_id",
                      "INTEGER REFERENCES sub_goals(id) ON DELETE SET NULL")) {
        return false;
    }
    //一条日志为子目标贡献的数值，默认 1（例如 15 分钟）
    if (!ensureColumn(database(), "logs", "amount", "REAL NOT NULL DEFAULT 1")) {
        return false;
    }
    //截止时间：空串表示不设截止
    if (!ensureColumn(database(), "logs", "due_time", "TEXT NOT NULL DEFAULT ''")) {
        return false;
    }
    //预计工时（小时），0 表示未估算
    if (!ensureColumn(database(), "logs", "estimated_hours", "REAL NOT NULL DEFAULT 0")) {
        return false;
    }
    return true;
}

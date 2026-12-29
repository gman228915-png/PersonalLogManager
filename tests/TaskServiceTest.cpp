//
// Created by hhh on 2026/12/14.
//

#include <QtTest>

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTime>

#include "database/DatabaseManager.h"
#include "services/TaskService.h"

//日志服务 / 仓储的落地测试：验证 SQLite 持久化与自动排序雏形
class TaskServiceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void persistsDueTimeAndEstimatedHours();
    void autoSortPutsUnfinishedFirst();
    void cleanupTestCase();

private:
    TaskService m_service;
};

void TaskServiceTest::initTestCase() {
    //测试用独立数据库文件，避免碰到真实数据
    const QString path = QDir(QDir::tempPath()).filePath("daily_record_unit_test.db");
    QFile::remove(path);
    QVERIFY(DatabaseManager::instance().open(path));
}

void TaskServiceTest::init() {
    //每个用例都从空表开始
    QVERIFY(m_service.clearTasks());
}

void TaskServiceTest::persistsDueTimeAndEstimatedHours() {
    const QDate date = QDate::currentDate();
    Task task(QStringLiteral("写周报"));
    task.setLogDate(date);
    const int id = m_service.addTask(task);
    QVERIFY(id > 0);

    Task loaded;
    QVERIFY(m_service.getTaskById(id, &loaded));

    const QDateTime dueTime(QDate::currentDate(), QTime(18, 30));
    loaded.setDueTime(dueTime);
    loaded.setEstimatedHours(2.5);
    QVERIFY(m_service.updateTask(loaded));

    //重新读一遍，确认字段真的落到了 SQLite
    Task reloaded;
    QVERIFY(m_service.getTaskById(id, &reloaded));
    QCOMPARE(reloaded.getDueTime(), dueTime);
    QCOMPARE(reloaded.getEstimatedHours(), 2.5);
    QVERIFY(!reloaded.isOverdue(QDateTime(QDate::currentDate(), QTime(18, 0))));
    QVERIFY(reloaded.isOverdue(QDateTime(QDate::currentDate(), QTime(19, 0))));
}

void TaskServiceTest::autoSortPutsUnfinishedFirst() {
    const QDate date = QDate::currentDate();

    auto addTask = [&](const QString &title, const QTime &dueTime, double hours, bool completed) {
        Task task(title);
        task.setLogDate(date);
        if (!dueTime.isNull()) {
            task.setDueTime(QDateTime(date, dueTime));
        }
        task.setEstimatedHours(hours);
        task.setCompleted(completed);
        return m_service.addTask(task);
    };

    //故意按乱序插入
    const int doneId = addTask(QStringLiteral("已完成"), QTime(9, 0), 1.0, true);
    const int noDueLongId = addTask(QStringLiteral("无截止-大工时"), QTime(), 3.0, false);
    const int lateId = addTask(QStringLiteral("晚截止"), QTime(18, 0), 1.0, false);
    const int noDueShortId = addTask(QStringLiteral("无截止-小工时"), QTime(), 1.0, false);
    const int earlyId = addTask(QStringLiteral("早截止"), QTime(12, 0), 4.0, false);

    QVERIFY(m_service.autoSortDate(date));

    const QList<Task> sorted = m_service.getTasksByDate(date);
    QCOMPARE(sorted.size(), 5);
    //未完成 > 截止早的 > 截止晚的 > 无截止按工时从短到长 > 已完成
    QCOMPARE(sorted.at(0).getId(), earlyId);
    QCOMPARE(sorted.at(1).getId(), lateId);
    QCOMPARE(sorted.at(2).getId(), noDueShortId);
    QCOMPARE(sorted.at(3).getId(), noDueLongId);
    QCOMPARE(sorted.at(4).getId(), doneId);
}

void TaskServiceTest::cleanupTestCase() {
    m_service.clearTasks();
    DatabaseManager::instance().close();
}

QTEST_GUILESS_MAIN(TaskServiceTest)

#include "TaskServiceTest.moc"

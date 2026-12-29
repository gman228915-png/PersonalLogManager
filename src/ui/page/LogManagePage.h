//
// Created by hhh on 2026/12/19.
//

#ifndef PROJECT_LOGMANAGEPAGE_H
#define PROJECT_LOGMANAGEPAGE_H

#include <QList>
#include <QWidget>

#include "models/Task.h"

class QDateEdit;
class QFrame;
class QGridLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTableWidget;
class QTableWidgetItem;
class GoalService;
class TaskService;

//日志管理界面：左侧筛选控件，中间日志表格，右侧长期目标概览 + 月度方块图
class LogManagePage : public QWidget {
    Q_OBJECT
public:
    explicit LogManagePage(TaskService *service, GoalService *goalService,
                           QWidget *parent = nullptr);
    ~LogManagePage() override = default;

    //重新查询并刷新表格、统计、目标概览与右侧月份方块
    void refresh();

signals:
    //数据变化（删除/编辑）后通知外层，让每日日志页同步
    void tasksChanged();
    //请求切到“目标设置”页签（右侧目标卡片里的按钮/双击触发）
    void goalSettingsRequested();

private slots:
    void onResetFilters();
    void onEditSelected();
    void onDeleteSelected();
    void onRowDoubleClicked(QTableWidgetItem *item);
    void onContextMenu(const QPoint &pos);

private:
    void initUI();
    void initStyle();
    void initConnections();
    void fillTable(const QList<Task> &tasks);

    //重建右侧“一个大矩形 + 28~31 个日方块”的月份图
    void rebuildMonthGrid();

    //刷新右侧长期目标概览（进行中目标 + 当前进度）
    void refreshGoalCard();

    //当前选中行的日志 id，没选中返回 -1
    int selectedTaskId() const;
    //弹出编辑框并保存
    void openEditor(int taskId);

    //业务层对象（不拥有）
    TaskService *m_taskService = nullptr;
    //编辑日志时需要它填充“关联子目标”下拉框
    GoalService *m_goalService = nullptr;
    //左侧筛选区
    QLineEdit *m_keywordEdit = nullptr;
    QDateEdit *m_fromEdit = nullptr;
    QDateEdit *m_toEdit = nullptr;
    QPushButton *m_searchButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    //中间表格区
    QTableWidget *m_table = nullptr;
    QLabel *m_statsLabel = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    //右侧目标概览卡片
    QFrame *m_goalCard = nullptr;
    QListWidget *m_goalList = nullptr;
    QPushButton *m_goalSettingsButton = nullptr;
    //右侧月份区
    QFrame *m_monthCard = nullptr;
    QLabel *m_monthLabel = nullptr;
    QLabel *m_monthSummary = nullptr;
    QGridLayout *m_monthGrid = nullptr;
};

#endif //PROJECT_LOGMANAGEPAGE_H

//
// Created by hhh on 2026/12/19.
//

#ifndef PROJECT_LOGMANAGEWINDOW_H
#define PROJECT_LOGMANAGEWINDOW_H

#include <QWidget>

class GoalPage;
class GoalService;
class LogManagePage;
class QTabWidget;
class TaskService;

//日志管理独立窗口：和每日日志窗口共用一个程序、一份数据库
//内含“日志 / 目标”两个页签
class LogManageWindow : public QWidget {
    Q_OBJECT
public:
    explicit LogManageWindow(TaskService *service, GoalService *goalService,
                             QWidget *parent = nullptr);
    ~LogManageWindow() override = default;

    //重新查库刷新当前页签
    void refresh();

    //直接打开“目标设置”页签（托盘菜单入口用）
    void showGoalSettings();

protected:
    //每次显示时刷新一次，保证看到最新数据
    void showEvent(QShowEvent *event) override;
private slots:
void showPreviousDay();
void showNextDay();
void showToday();
void togglePin(bool pinned);
void minimizeWindow();
private:
    QTabWidget *m_tabs = nullptr;
    LogManagePage *m_page = nullptr;
    GoalPage *m_goalPage = nullptr;
};

#endif //PROJECT_LOGMANAGEWINDOW_H

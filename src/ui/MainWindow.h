//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_MAINWINDOW_H
#define PROJECT_MAINWINDOW_H

#include <QWidget>

#include "services/GoalService.h"
#include "services/TaskService.h"

class QAction;
class QCloseEvent;
class QMenu;
class QSystemTrayIcon;
class LogManagerWidget;
class LogManageWindow;

//程序入口窗口：无边框的每日日志小窗口 + 系统托盘
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    //关闭按钮 / Alt+F4 都只是收进托盘，程序继续在后台运行
    void closeEvent(QCloseEvent *event) override;

private slots:
    //打开（或唤起）日志管理窗口
    void openManageWindow();
    //直接打开目标设置页签
    void openGoalSettings();
    //把每日日志窗口重新显示出来
    void showDailyWindow();

private:
    void initUI();
    void initTray();

    //两个窗口共用同一个服务，保证数据一致
    TaskService m_taskService;
    GoalService m_goalService;
    LogManagerWidget *m_dailyPage = nullptr;
    LogManageWindow *m_manageWindow = nullptr;
    //托盘
    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayMenu = nullptr;
};

#endif //PROJECT_MAINWINDOW_H

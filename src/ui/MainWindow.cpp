//
// Created by hhh on 2026/12/14.
//

#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QVBoxLayout>

#include "ui/LogManageWindow.h"
#include "ui/page/LogManagerWidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent) {
    setObjectName("mainWindow");
    setWindowTitle("Daily Record");
    //去掉系统标题栏，做成贴在桌面上的小窗口
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    //开启半透明背景，贴纸圆角外才会真正透出桌面
    setAttribute(Qt::WA_TranslucentBackground, true);
    setFixedSize(400, 300);

    initUI();
    initTray();
}

void MainWindow::initUI() {
    //只放一个每日日志页，铺满整个窗口
    m_dailyPage = new LogManagerWidget(&m_taskService, this);
    m_dailyPage->setBackgroundImage(":/images/src/resources/images/sticky_note.png");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(m_dailyPage);

    setStyleSheet("QWidget { font-family: \"Microsoft YaHei\"; }");
}

//系统托盘：唯一常驻入口，日志管理窗口从这里调出
void MainWindow::initTray() {
    m_trayIcon = new QSystemTrayIcon(QApplication::windowIcon(), this);
    m_trayIcon->setToolTip("Daily Record · 每日日志");

    m_trayMenu = new QMenu(this);
    QAction *showAction = m_trayMenu->addAction("显示每日日志");
    QAction *manageAction = m_trayMenu->addAction("日志管理");
    QAction *goalAction = m_trayMenu->addAction("目标设置");
    m_trayMenu->addSeparator();
    QAction *quitAction = m_trayMenu->addAction("退出");

    connect(showAction, &QAction::triggered, this, &MainWindow::showDailyWindow);
    connect(manageAction, &QAction::triggered, this, &MainWindow::openManageWindow);
    connect(goalAction, &QAction::triggered, this, &MainWindow::openGoalSettings);
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    m_trayIcon->setContextMenu(m_trayMenu);
    //左键单击托盘图标：把每日日志窗口叫回前台
    connect(m_trayIcon, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger) {
                    showDailyWindow();
                }
            });
    m_trayIcon->show();
}

void MainWindow::showDailyWindow() {
    //每次叫回前台都重新拉一次数据，“自动补建”的日志才能立刻看到
    if (m_dailyPage) {
        m_dailyPage->refresh();
    }
    show();
    raise();
    activateWindow();
}

void MainWindow::openManageWindow() {
    //懒加载：第一次打开才创建独立窗口
    if (!m_manageWindow) {
        m_manageWindow = new LogManageWindow(&m_taskService, &m_goalService);
    }
    m_manageWindow->show();
    m_manageWindow->raise();
    m_manageWindow->activateWindow();
}

void MainWindow::openGoalSettings() {
    if (!m_manageWindow) {
        m_manageWindow = new LogManageWindow(&m_taskService, &m_goalService);
    }
    m_manageWindow->showGoalSettings();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    //收进托盘，不退出程序
    hide();
    event->ignore();
}

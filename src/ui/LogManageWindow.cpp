//
// Created by hhh on 2026/12/19.
//

#include "LogManageWindow.h"

#include <QTabWidget>
#include <QVBoxLayout>

#include "ui/page/GoalPage.h"
#include "ui/page/LogManagePage.h"

LogManageWindow::LogManageWindow(TaskService *service, GoalService *goalService, QWidget *parent)
    : QWidget(parent) {
    setWindowTitle("日志管理");
    resize(1000, 660);
    setMinimumSize(880, 580);
    //关掉这个窗口不影响程序运行，只是隐藏
    setAttribute(Qt::WA_QuitOnClose, false);

    m_page = new LogManagePage(service, goalService, this);
    m_goalPage = new GoalPage(service, goalService, this);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName("manageTabs");
    m_tabs->addTab(m_page, "日志");
    m_tabs->addTab(m_goalPage, "目标设置");

    //目标页签改了日志（自动补建）时，日志页签需要重新查一次
    connect(m_goalPage, &GoalPage::logsChanged, m_page, [this]() { m_page->refresh(); });
    //日志页右侧的目标卡片可以直接跳到目标设置
    connect(m_page, &LogManagePage::goalSettingsRequested, this, [this]() {
        m_goalPage->refresh();
        m_tabs->setCurrentWidget(m_goalPage);
    });
    //切换页签时刷新目标页签，否则在日志页勾完一条回来进度还是旧的
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) {
        QWidget *page = m_tabs->widget(index);
        if (m_page && page == m_page) {
            m_page->refresh();
        } else if (m_goalPage && page == m_goalPage) {
            m_goalPage->refresh();
        }
    });

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_tabs);

    setStyleSheet(R"(
        QTabWidget#manageTabs::pane {
            border: none;
        }
        QTabWidget#manageTabs QTabBar::tab {
            background: #F0F2F5;
            color: #555B63;
            padding: 8px 22px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
        }
        QTabWidget#manageTabs QTabBar::tab:selected {
            background: #FFFFFF;
            color: #2F6FED;
            font-weight: bold;
        }
    )");
}

void LogManageWindow::refresh() {
    if (!m_tabs) {
        return;
    }
    //目标页签的改动（新增子目标、自动补建）会影响日志页签，所以两个一起刷新
    if (m_page) {
        m_page->refresh();
    }
    if (m_goalPage) {
        m_goalPage->refresh();
    }
}

void LogManageWindow::showGoalSettings() {
    if (!m_tabs || !m_goalPage) {
        return;
    }
    //先刷新再切页签，保证看到的是最新目标和进度
    m_goalPage->refresh();
    m_tabs->setCurrentWidget(m_goalPage);
    show();
    raise();
    activateWindow();
}

void LogManageWindow::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    refresh();
}

//
// Created by hhh on 2026/12/19.
//

#include "LogManagePage.h"

#include <QColor>
#include <QDate>
#include <QDateEdit>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "services/GoalService.h"
#include "services/TaskService.h"
#include "ui/dialogs/TaskDialog.h"

namespace {
//月份方块里每个日期小格子的边长
const int kDayCellSize = 24;
}

LogManagePage::LogManagePage(TaskService *service, GoalService *goalService, QWidget *parent)
    : QWidget(parent)
    , m_taskService(service)
    , m_goalService(goalService) {
    setObjectName("managePage");
    //自定义 QWidget 要让样式表里的背景真正绘制出来，必须打开这个属性
    setAttribute(Qt::WA_StyledBackground, true);
    initUI();
    initStyle();
    initConnections();
    refresh();
}

void LogManagePage::initUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(14);

    //1.顶部标题 + 统计
    auto *headerLayout = new QHBoxLayout();
    auto *titleLabel = new QLabel("日志管理", this);
    titleLabel->setObjectName("pageTitle");
    m_statsLabel = new QLabel(this);
    m_statsLabel->setObjectName("statsLabel");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_statsLabel);
    mainLayout->addLayout(headerLayout);

    //2.三栏内容：左侧筛选控件 / 中间表格 / 右侧月份方块
    auto *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(14);

    //2.1 左侧筛选卡片
    auto *filterCard = new QFrame(this);
    filterCard->setObjectName("panelCard");
    filterCard->setFixedWidth(200);

    auto *filterLayout = new QVBoxLayout(filterCard);
    filterLayout->setContentsMargins(14, 14, 14, 14);
    filterLayout->setSpacing(8);

    auto *filterTitle = new QLabel("筛选条件", filterCard);
    filterTitle->setObjectName("sectionTitle");
    filterLayout->addWidget(filterTitle);

    auto *keywordLabel = new QLabel("关键字", filterCard);
    keywordLabel->setObjectName("fieldLabel");
    m_keywordEdit = new QLineEdit(filterCard);
    m_keywordEdit->setPlaceholderText("标题或内容");
    m_keywordEdit->setClearButtonEnabled(true);
    filterLayout->addWidget(keywordLabel);
    filterLayout->addWidget(m_keywordEdit);

    auto *fromLabel = new QLabel("起始日期", filterCard);
    fromLabel->setObjectName("fieldLabel");
    m_fromEdit = new QDateEdit(filterCard);
    m_fromEdit->setCalendarPopup(true);
    m_fromEdit->setDisplayFormat("yyyy-MM-dd");
    m_fromEdit->setDate(QDate::currentDate().addDays(-30));
    filterLayout->addWidget(fromLabel);
    filterLayout->addWidget(m_fromEdit);

    auto *toLabel = new QLabel("结束日期", filterCard);
    toLabel->setObjectName("fieldLabel");
    m_toEdit = new QDateEdit(filterCard);
    m_toEdit->setCalendarPopup(true);
    m_toEdit->setDisplayFormat("yyyy-MM-dd");
    m_toEdit->setDate(QDate::currentDate());
    filterLayout->addWidget(toLabel);
    filterLayout->addWidget(m_toEdit);

    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);
    m_searchButton = new QPushButton("查询", filterCard);
    m_searchButton->setObjectName("primaryButton");
    m_resetButton = new QPushButton("重置", filterCard);
    m_resetButton->setObjectName("plainButton");
    buttonLayout->addWidget(m_searchButton, 1);
    buttonLayout->addWidget(m_resetButton, 1);
    filterLayout->addSpacing(4);
    filterLayout->addLayout(buttonLayout);
    filterLayout->addStretch();

    contentLayout->addWidget(filterCard);

    //2.2 中间表格 + 操作按钮
    auto *tableLayout = new QVBoxLayout();
    tableLayout->setSpacing(10);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({"日期", "标题", "内容", "状态", "紧急程度", "子目标",
                                        "截止时间", "预计工时"});
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    //内容过长时省略显示，避免自动换行把行高撑得不齐
    m_table->setWordWrap(false);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    tableLayout->addWidget(m_table, 1);

    auto *actionLayout = new QHBoxLayout();
    m_editButton = new QPushButton("编辑选中", this);
    m_editButton->setObjectName("plainButton");
    m_deleteButton = new QPushButton("删除选中", this);
    m_deleteButton->setObjectName("dangerButton");
    auto *hintLabel = new QLabel("双击行可编辑", this);
    hintLabel->setObjectName("hintLabel");
    actionLayout->addWidget(m_editButton);
    actionLayout->addWidget(m_deleteButton);
    actionLayout->addStretch();
    actionLayout->addWidget(hintLabel);
    tableLayout->addLayout(actionLayout);

    contentLayout->addLayout(tableLayout, 1);

    //2.3 右侧：长期目标概览 + 月份卡片
    auto *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(14);

    m_goalCard = new QFrame(this);
    m_goalCard->setObjectName("panelCard");
    m_goalCard->setFixedWidth(228);

    auto *goalCardLayout = new QVBoxLayout(m_goalCard);
    goalCardLayout->setContentsMargins(14, 12, 14, 12);
    goalCardLayout->setSpacing(6);

    auto *goalHeaderLayout = new QHBoxLayout();
    auto *goalTitle = new QLabel("长期目标", m_goalCard);
    goalTitle->setObjectName("sectionTitle");
    m_goalSettingsButton = new QPushButton("设置", m_goalCard);
    m_goalSettingsButton->setObjectName("linkButton");
    m_goalSettingsButton->setCursor(Qt::PointingHandCursor);
    goalHeaderLayout->addWidget(goalTitle);
    goalHeaderLayout->addStretch();
    goalHeaderLayout->addWidget(m_goalSettingsButton);
    goalCardLayout->addLayout(goalHeaderLayout);

    m_goalList = new QListWidget(m_goalCard);
    m_goalList->setObjectName("goalOverview");
    m_goalList->setMaximumHeight(126);
    m_goalList->setToolTip("双击进入目标设置");
    goalCardLayout->addWidget(m_goalList);
    rightLayout->addWidget(m_goalCard);

    //2.4 月份卡片：一个大矩形里放 28~31 个日方块
    m_monthCard = new QFrame(this);
    m_monthCard->setObjectName("panelCard");
    m_monthCard->setFixedWidth(228);

    auto *monthLayout = new QVBoxLayout(m_monthCard);
    monthLayout->setContentsMargins(14, 14, 14, 14);
    monthLayout->setSpacing(8);

    m_monthLabel = new QLabel(m_monthCard);
    m_monthLabel->setObjectName("monthTitle");
    m_monthSummary = new QLabel(m_monthCard);
    m_monthSummary->setObjectName("monthSummary");
    monthLayout->addWidget(m_monthLabel);
    monthLayout->addWidget(m_monthSummary);

    m_monthGrid = new QGridLayout();
    m_monthGrid->setHorizontalSpacing(4);
    m_monthGrid->setVerticalSpacing(4);
    m_monthGrid->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    monthLayout->addLayout(m_monthGrid);
    monthLayout->addStretch();

    rightLayout->addWidget(m_monthCard);
    rightLayout->addStretch();
    contentLayout->addLayout(rightLayout);

    mainLayout->addLayout(contentLayout, 1);
}

void LogManagePage::initStyle() {
    setStyleSheet(R"(
        QWidget#managePage {
            background: #F5F6F8;
        }

        QLabel#pageTitle {
            color: #2C2C2C;
            font-size: 24px;
            font-weight: bold;
        }

        QLabel#statsLabel {
            color: #70757D;
            font-size: 13px;
        }

        QLabel#hintLabel {
            color: #8A8F99;
            font-size: 12px;
        }

        QFrame#panelCard {
            background: #FFFFFF;
            border: 1px solid #E6E8EB;
            border-radius: 10px;
        }

        QLabel#sectionTitle {
            color: #2C2C2C;
            font-size: 13px;
            font-weight: bold;
        }

        QLabel#fieldLabel {
            color: #8A8F99;
            font-size: 12px;
        }

        QLabel#monthTitle {
            color: #2C2C2C;
            font-size: 16px;
            font-weight: bold;
        }

        QLabel#monthSummary {
            color: #8A8F99;
            font-size: 12px;
        }

        QListWidget#goalOverview {
            background: transparent;
            border: none;
            outline: none;
            color: #3A3F47;
            font-size: 12px;
        }

        QListWidget#goalOverview::item {
            padding: 4px 2px;
        }

        QListWidget#goalOverview::item:selected {
            background: #E9F0FE;
            color: #1F3F8F;
            border-radius: 6px;
        }

        QPushButton#linkButton {
            background: transparent;
            border: none;
            color: #2F6FED;
            font-size: 12px;
            padding: 0px;
        }

        QPushButton#linkButton:hover {
            color: #2560D4;
        }

        QLabel#weekdayLabel {
            color: #9AA0A9;
            font-size: 11px;
        }

        QLineEdit, QDateEdit {
            background: #FFFFFF;
            border: 1px solid #DCDFE6;
            border-radius: 8px;
            padding: 6px 8px;
            color: #2C2C2C;
        }

        QLineEdit:focus, QDateEdit:focus {
            border-color: #2F6FED;
        }

        QPushButton#primaryButton {
            background: #2F6FED;
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            padding: 7px 18px;
        }

        QPushButton#primaryButton:hover {
            background: #2560D4;
        }

        QPushButton#plainButton {
            background: #FFFFFF;
            color: #3A3F47;
            border: 1px solid #DCDFE6;
            border-radius: 8px;
            padding: 7px 16px;
        }

        QPushButton#plainButton:hover {
            border-color: #2F6FED;
            color: #2F6FED;
        }

        QPushButton#dangerButton {
            background: #FFFFFF;
            color: #D64545;
            border: 1px solid #F0C9C9;
            border-radius: 8px;
            padding: 7px 16px;
        }

        QPushButton#dangerButton:hover {
            background: #FDF1F1;
            border-color: #D64545;
        }

        QPushButton#dayCell {
            background: #F4F5F7;
            border: none;
            border-radius: 6px;
            color: #5A606A;
            font-size: 12px;
            padding: 0px;
        }

        QPushButton#dayCell:hover {
            background: #E4EBFB;
            color: #2F6FED;
        }

        QPushButton#dayCellWithLog {
            background: #E9F0FE;
            border: none;
            border-radius: 6px;
            color: #2F6FED;
            font-size: 12px;
            font-weight: bold;
            padding: 0px;
        }

        QPushButton#dayCellWithLog:hover {
            background: #D8E5FD;
        }

        QPushButton#dayCellSelected {
            background: #2F6FED;
            border: none;
            border-radius: 6px;
            color: #FFFFFF;
            font-size: 12px;
            font-weight: bold;
            padding: 0px;
        }

        QTableWidget {
            background: #FFFFFF;
            border: 1px solid #E6E8EB;
            border-radius: 10px;
            color: #2C2C2C;
            selection-background-color: #E9F0FE;
            selection-color: #1F2937;
        }

        QHeaderView::section {
            background: #FAFAFB;
            color: #555B63;
            font-weight: bold;
            border: none;
            border-bottom: 1px solid #E6E8EB;
            padding: 8px;
        }

        QTableCornerButton::section {
            background: #FAFAFB;
            border: none;
        }
    )");
}

void LogManagePage::initConnections() {
    connect(m_searchButton, &QPushButton::clicked, this, &LogManagePage::refresh);
    connect(m_keywordEdit, &QLineEdit::returnPressed, this, &LogManagePage::refresh);
    connect(m_resetButton, &QPushButton::clicked, this, &LogManagePage::onResetFilters);
    connect(m_editButton, &QPushButton::clicked, this, &LogManagePage::onEditSelected);
    connect(m_deleteButton, &QPushButton::clicked, this, &LogManagePage::onDeleteSelected);
    connect(m_table, &QTableWidget::itemDoubleClicked, this, &LogManagePage::onRowDoubleClicked);
    connect(m_table, &QTableWidget::customContextMenuRequested, this, &LogManagePage::onContextMenu);
    //右侧目标卡片：点“设置”或双击列表都跳到目标设置页签
    connect(m_goalSettingsButton, &QPushButton::clicked,
            this, &LogManagePage::goalSettingsRequested);
    connect(m_goalList, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *) { emit goalSettingsRequested(); });
}

void LogManagePage::refresh() {
    if (!m_taskService) {
        return;
    }
    const QString keyword = m_keywordEdit->text().trimmed();
    const QList<Task> tasks = m_taskService->searchTasks(keyword, m_fromEdit->date(), m_toEdit->date());
    fillTable(tasks);
    rebuildMonthGrid();
    refreshGoalCard();

    m_statsLabel->setText(QString("筛选结果 %1 条 ｜ 全部 %2 条 ｜ 已完成 %3 条")
                              .arg(tasks.size())
                              .arg(m_taskService->getTaskCount())
                              .arg(m_taskService->getCompletedCount()));
}

void LogManagePage::fillTable(const QList<Task> &tasks) {
    m_table->setRowCount(0);
    //“目标 · 子目标”的名字先一次性查出来，避免每行都去访问数据库
    QHash<int, QString> subGoalNames;
    if (m_goalService) {
        QHash<int, QString> goalTitles;
        const QList<Goal> goals = m_goalService->getAllGoals();
        for (const Goal &goal : goals) {
            goalTitles.insert(goal.getId(), goal.getTitle());
        }
        const QList<SubGoal> subGoals = m_goalService->getAllSubGoals();
        for (const SubGoal &subGoal : subGoals) {
            const QString goalTitle = goalTitles.value(subGoal.getGoalId());
            subGoalNames.insert(subGoal.getId(),
                                goalTitle.isEmpty()
                                    ? subGoal.getTitle()
                                    : QString("%1 · %2").arg(goalTitle, subGoal.getTitle()));
        }
    }
    //同一天内按顺序算优先级：当天第 1 条红、第 2 条橙，依次向下
    QHash<QDate, int> rankOfDate;
    for (const Task &task : tasks) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        //第 0 列保存日志 id，后面所有操作都按 id 定位
        auto *dateItem = new QTableWidgetItem(task.getLogDate().toString("yyyy-MM-dd"));
        dateItem->setData(Qt::UserRole, task.getId());
        m_table->setItem(row, 0, dateItem);

        m_table->setItem(row, 1, new QTableWidgetItem(task.getTitle()));

        QString content = task.getDescription();
        content.replace('\n', ' ');
        auto *contentItem = new QTableWidgetItem(content);
        contentItem->setToolTip(task.getDescription());
        m_table->setItem(row, 2, contentItem);

        auto *statusItem = new QTableWidgetItem(task.isCompleted() ? "已完成" : "进行中");
        statusItem->setForeground(task.isCompleted() ? QColor("#2E7D32") : QColor("#8A8F99"));
        m_table->setItem(row, 3, statusItem);

        const int rank = rankOfDate.value(task.getLogDate(), 0);
        rankOfDate.insert(task.getLogDate(), rank + 1);
        auto *urgencyItem = new QTableWidgetItem(Task::colorNameForRank(rank));
        urgencyItem->setForeground(QColor(Task::colorHexForRank(rank)));
        m_table->setItem(row, 4, urgencyItem);

        const QString subGoalName = subGoalNames.value(task.getSubGoalId());
        auto *subGoalItem = new QTableWidgetItem(subGoalName.isEmpty() ? "—" : subGoalName);
        subGoalItem->setToolTip(subGoalName);
        m_table->setItem(row, 5, subGoalItem);

        //截止时间：逾期未完成标红，方便一眼看出该先做哪条
        auto *dueItem = new QTableWidgetItem(
            task.getDueTime().isValid()
                ? task.getDueTime().toString("yyyy-MM-dd HH:mm")
                : QStringLiteral("—"));
        if (task.isOverdue()) {
            dueItem->setForeground(QColor("#D64545"));
            dueItem->setToolTip("已逾期");
        }
        m_table->setItem(row, 6, dueItem);

        auto *hoursItem = new QTableWidgetItem(
            task.getEstimatedHours() > 0.0
                ? QString("%1 小时").arg(task.getEstimatedHours(), 0, 'f', 1)
                : QStringLiteral("—"));
        m_table->setItem(row, 7, hoursItem);
    }
}

//右侧目标概览：只列进行中的长期目标，并显示当前聚合进度
void LogManagePage::refreshGoalCard() {
    if (!m_goalList) {
        return;
    }
    m_goalList->clear();
    if (!m_goalService) {
        return;
    }
    const QDate today = QDate::currentDate();
    const QList<Goal> goals = m_goalService->getAllGoals();
    int shown = 0;
    for (const Goal &goal : goals) {
        if (goal.getStatus() != Goal::Status::Active) {
            continue;
        }
        const int percent = qRound(m_goalService->getGoalProgress(goal.getId(), today) * 100.0);
        auto *item = new QListWidgetItem(
            QString("%1   %2%").arg(goal.getTitle()).arg(percent), m_goalList);
        item->setToolTip(goal.getDescription().isEmpty() ? QString("双击进入目标设置")
                                                         : goal.getDescription());
        if (++shown >= 5) {
            break;
        }
    }
    if (m_goalList->count() == 0) {
        auto *item = new QListWidgetItem(QStringLiteral("还没有进行中的目标"), m_goalList);
        item->setFlags(Qt::NoItemFlags);
        item->setToolTip("点右上角“设置”新建长期目标");
    }
}

//右侧月份图：一个大矩形（卡片）里按周排布 28~31 个日方块
void LogManagePage::rebuildMonthGrid() {
    if (!m_taskService || !m_monthGrid) {
        return;
    }
    //先清空上一次生成的方块
    while (QLayoutItem *item = m_monthGrid->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }

    //展示“结束日期”所在的月份，和筛选范围保持一致
    const QDate selectedDate = m_toEdit->date();
    const QDate firstDay(selectedDate.year(), selectedDate.month(), 1);
    const QDate lastDay = firstDay.addMonths(1).addDays(-1);
    m_monthLabel->setText(QString("%1年%2月").arg(firstDay.year()).arg(firstDay.month()));

    const QHash<QDate, int> counts = m_taskService->getCountsByDate(firstDay, lastDay);
    int monthTotal = 0;
    for (auto it = counts.constBegin(); it != counts.constEnd(); ++it) {
        monthTotal += it.value();
    }
    m_monthSummary->setText(QString("本月 %1 条日志").arg(monthTotal));

    //第一行是星期表头，周一排第一列，和日期方块的列对齐
    static const char *weekdays[] = {"一", "二", "三", "四", "五", "六", "日"};
    for (int column = 0; column < 7; ++column) {
        auto *weekdayLabel = new QLabel(QString::fromUtf8(weekdays[column]), m_monthCard);
        weekdayLabel->setObjectName("weekdayLabel");
        weekdayLabel->setAlignment(Qt::AlignCenter);
        weekdayLabel->setFixedSize(kDayCellSize, kDayCellSize);
        m_monthGrid->addWidget(weekdayLabel, 0, column);
    }

    const int firstColumn = firstDay.dayOfWeek() - 1; //周一=0，周日=6
    for (QDate date = firstDay; date <= lastDay; date = date.addDays(1)) {
        const int index = firstColumn + date.day() - 1;
        const int row = index / 7 + 1; //第 0 行被星期表头占用
        const int column = index % 7;

        const int count = counts.value(date, 0);
        auto *cell = new QPushButton(QString::number(date.day()), m_monthCard);
        cell->setFixedSize(kDayCellSize, kDayCellSize);
        cell->setCursor(Qt::PointingHandCursor);
        if (date == selectedDate) {
            cell->setObjectName("dayCellSelected");
        } else if (count > 0) {
            cell->setObjectName("dayCellWithLog");
        } else {
            cell->setObjectName("dayCell");
        }
        cell->setToolTip(count > 0
                             ? QString("%1 · %2 条日志").arg(date.toString("M月d日")).arg(count)
                             : QString("%1 · 无日志").arg(date.toString("M月d日")));

        //点某一天：筛选范围收窄到这一天
        connect(cell, &QPushButton::clicked, this, [this, date]() {
            m_fromEdit->setDate(date);
            m_toEdit->setDate(date);
            refresh();
        });
        m_monthGrid->addWidget(cell, row, column);
    }
}

int LogManagePage::selectedTaskId() const {
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        return -1;
    }
    QTableWidgetItem *item = m_table->item(rows.first().row(), 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

void LogManagePage::openEditor(int taskId) {
    if (!m_taskService || taskId <= 0) {
        return;
    }
    Task task;
    if (!m_taskService->getTaskById(taskId, &task)) {
        return;
    }
    TaskDialog dialog(m_goalService, this);
    dialog.setWindowTitle("编辑日志");
    dialog.setTask(task);
    if (dialog.exec() == QDialog::Accepted) {
        m_taskService->updateTask(dialog.task());
        refresh();
        emit tasksChanged();
    }
}

void LogManagePage::onEditSelected() {
    const int id = selectedTaskId();
    if (id <= 0) {
        QMessageBox::information(this, "提示", "请先在表格中选中一条日志。");
        return;
    }
    openEditor(id);
}

void LogManagePage::onDeleteSelected() {
    const int id = selectedTaskId();
    if (id <= 0) {
        QMessageBox::information(this, "提示", "请先在表格中选中一条日志。");
        return;
    }
    Task task;
    if (!m_taskService || !m_taskService->getTaskById(id, &task)) {
        return;
    }
    if (QMessageBox::question(this, "删除日志",
                              QString("确定删除「%1」吗？删除后不可恢复。").arg(task.getTitle()))
        != QMessageBox::Yes) {
        return;
    }
    m_taskService->removeTaskById(id);
    refresh();
    emit tasksChanged();
}

void LogManagePage::onRowDoubleClicked(QTableWidgetItem *item) {
    if (!item) {
        return;
    }
    QTableWidgetItem *idItem = m_table->item(item->row(), 0);
    if (idItem) {
        openEditor(idItem->data(Qt::UserRole).toInt());
    }
}

void LogManagePage::onContextMenu(const QPoint &pos) {
    QTableWidgetItem *item = m_table->itemAt(pos);
    if (!item) {
        return;
    }
    m_table->selectRow(item->row());

    QMenu menu(this);
    QAction *editAction = menu.addAction("编辑");
    QAction *deleteAction = menu.addAction("删除");
    QAction *chosen = menu.exec(m_table->viewport()->mapToGlobal(pos));
    if (chosen == editAction) {
        onEditSelected();
    } else if (chosen == deleteAction) {
        onDeleteSelected();
    }
}

void LogManagePage::onResetFilters() {
    m_keywordEdit->clear();
    m_fromEdit->setDate(QDate::currentDate().addDays(-30));
    m_toEdit->setDate(QDate::currentDate());
    refresh();
}

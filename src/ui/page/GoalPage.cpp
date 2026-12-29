//
// Created by hhh on 2026/12/21.
//

#include "GoalPage.h"

#include <QColor>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "models/Goal.h"
#include "models/SubGoal.h"
#include "services/GoalService.h"
#include "services/TaskService.h"
#include "ui/dialogs/GoalDialog.h"
#include "ui/dialogs/SubGoalDialog.h"

GoalPage::GoalPage(TaskService *taskService, GoalService *goalService, QWidget *parent)
    : QWidget(parent)
    , m_taskService(taskService)
    , m_goalService(goalService) {
    setObjectName("goalPage");
    //自定义 QWidget 要让样式表里的背景真正绘制出来，必须打开这个属性
    setAttribute(Qt::WA_StyledBackground, true);
    initUI();
    initStyle();
    initConnections();
    refresh();
}

void GoalPage::initUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(14);

    //1.顶部标题 + 今日推荐
    auto *headerLayout = new QHBoxLayout();
    auto *titleLabel = new QLabel("目标管理", this);
    titleLabel->setObjectName("pageTitle");
    m_statsLabel = new QLabel(this);
    m_statsLabel->setObjectName("statsLabel");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_statsLabel);
    mainLayout->addLayout(headerLayout);

    m_focusLabel = new QLabel(this);
    m_focusLabel->setObjectName("focusLabel");
    mainLayout->addWidget(m_focusLabel);

    //2.左右分栏：目标列表 / 目标详情
    auto *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(14);

    //2.1 左侧目标列表
    auto *goalCard = new QFrame(this);
    goalCard->setObjectName("panelCard");
    goalCard->setFixedWidth(240);

    auto *goalLayout = new QVBoxLayout(goalCard);
    goalLayout->setContentsMargins(14, 14, 14, 14);
    goalLayout->setSpacing(8);

    auto *goalTitle = new QLabel("长期目标", goalCard);
    goalTitle->setObjectName("sectionTitle");
    goalLayout->addWidget(goalTitle);

    m_goalList = new QListWidget(goalCard);
    m_goalList->setObjectName("goalList");
    m_goalList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_goalList->setWordWrap(true);
    goalLayout->addWidget(m_goalList, 1);

    m_addGoalButton = new QPushButton("新建目标", goalCard);
    m_addGoalButton->setObjectName("primaryButton");
    m_editGoalButton = new QPushButton("编辑", goalCard);
    m_editGoalButton->setObjectName("plainButton");
    m_deleteGoalButton = new QPushButton("删除", goalCard);
    m_deleteGoalButton->setObjectName("dangerButton");

    auto *goalButtonLayout = new QHBoxLayout();
    goalButtonLayout->setSpacing(8);
    goalButtonLayout->addWidget(m_editGoalButton, 1);
    goalButtonLayout->addWidget(m_deleteGoalButton, 1);
    goalLayout->addWidget(m_addGoalButton);
    goalLayout->addLayout(goalButtonLayout);

    contentLayout->addWidget(goalCard);

    //2.2 右侧详情 + 子目标表格
    auto *detailLayout = new QVBoxLayout();
    detailLayout->setSpacing(12);

    auto *detailCard = new QFrame(this);
    detailCard->setObjectName("panelCard");
    auto *detailCardLayout = new QVBoxLayout(detailCard);
    detailCardLayout->setContentsMargins(16, 14, 16, 14);
    detailCardLayout->setSpacing(8);

    m_goalTitleLabel = new QLabel(detailCard);
    m_goalTitleLabel->setObjectName("goalTitle");
    m_goalMetaLabel = new QLabel(detailCard);
    m_goalMetaLabel->setObjectName("goalMeta");
    m_goalDescLabel = new QLabel(detailCard);
    m_goalDescLabel->setObjectName("goalDesc");
    m_goalDescLabel->setWordWrap(true);

    m_progressBar = new QProgressBar(detailCard);
    m_progressBar->setRange(0, 100);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFormat("总进度 %p%");
    m_progressBar->setFixedHeight(18);

    detailCardLayout->addWidget(m_goalTitleLabel);
    detailCardLayout->addWidget(m_goalMetaLabel);
    detailCardLayout->addWidget(m_goalDescLabel);
    detailCardLayout->addWidget(m_progressBar);
    detailLayout->addWidget(detailCard);

    m_subGoalTable = new QTableWidget(this);
    m_subGoalTable->setColumnCount(5);
    m_subGoalTable->setHorizontalHeaderLabels({"子目标", "周期", "目标值", "本期完成", "自动补建"});
    m_subGoalTable->verticalHeader()->setVisible(false);
    m_subGoalTable->verticalHeader()->setDefaultSectionSize(34);
    m_subGoalTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_subGoalTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_subGoalTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_subGoalTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_subGoalTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_subGoalTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_subGoalTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_subGoalTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_subGoalTable->setAlternatingRowColors(true);
    m_subGoalTable->setShowGrid(false);
    m_subGoalTable->setWordWrap(false);
    detailLayout->addWidget(m_subGoalTable, 1);

    auto *subGoalButtonLayout = new QHBoxLayout();
    m_addSubGoalButton = new QPushButton("新增子目标", this);
    m_addSubGoalButton->setObjectName("primaryButton");
    m_editSubGoalButton = new QPushButton("编辑子目标", this);
    m_editSubGoalButton->setObjectName("plainButton");
    m_deleteSubGoalButton = new QPushButton("删除子目标", this);
    m_deleteSubGoalButton->setObjectName("dangerButton");
    auto *hintLabel = new QLabel("双击行可编辑；子目标进度由日志自动累计", this);
    hintLabel->setObjectName("hintLabel");
    subGoalButtonLayout->addWidget(m_addSubGoalButton);
    subGoalButtonLayout->addWidget(m_editSubGoalButton);
    subGoalButtonLayout->addWidget(m_deleteSubGoalButton);
    subGoalButtonLayout->addStretch();
    subGoalButtonLayout->addWidget(hintLabel);
    detailLayout->addLayout(subGoalButtonLayout);

    contentLayout->addLayout(detailLayout, 1);
    mainLayout->addLayout(contentLayout, 1);
}

void GoalPage::initStyle() {
    setStyleSheet(R"(
        QWidget#goalPage {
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

        QLabel#focusLabel {
            color: #2F6FED;
            font-size: 13px;
            background: #E9F0FE;
            border-radius: 8px;
            padding: 8px 12px;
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

        QLabel#goalTitle {
            color: #2C2C2C;
            font-size: 18px;
            font-weight: bold;
        }

        QLabel#goalMeta {
            color: #70757D;
            font-size: 12px;
        }

        QLabel#goalDesc {
            color: #555B63;
            font-size: 13px;
        }

        QListWidget#goalList {
            background: #FFFFFF;
            border: none;
            outline: none;
            color: #2C2C2C;
        }

        QListWidget#goalList::item {
            padding: 8px 10px;
            border-radius: 8px;
            margin-bottom: 4px;
        }

        QListWidget#goalList::item:hover {
            background: #F2F5FA;
        }

        QListWidget#goalList::item:selected {
            background: #E9F0FE;
            color: #1F3F8F;
        }

        QProgressBar {
            background: #EEF1F5;
            border: none;
            border-radius: 6px;
            color: #3A3F47;
            font-size: 12px;
            text-align: center;
        }

        QProgressBar::chunk {
            background: #2F6FED;
            border-radius: 6px;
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

        QPushButton#primaryButton:disabled {
            background: #B9C7E6;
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

        QPushButton#plainButton:disabled {
            color: #B4B9C1;
            border-color: #EAECF0;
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

        QPushButton#dangerButton:disabled {
            color: #C9C9C9;
            border-color: #EFEFEF;
        }
    )");
}

void GoalPage::initConnections() {
    connect(m_goalList, &QListWidget::currentItemChanged,
            this, &GoalPage::onGoalSelectionChanged);
    connect(m_addGoalButton, &QPushButton::clicked, this, &GoalPage::onAddGoal);
    connect(m_editGoalButton, &QPushButton::clicked, this, &GoalPage::onEditGoal);
    connect(m_deleteGoalButton, &QPushButton::clicked, this, &GoalPage::onDeleteGoal);
    connect(m_addSubGoalButton, &QPushButton::clicked, this, &GoalPage::onAddSubGoal);
    connect(m_editSubGoalButton, &QPushButton::clicked, this, &GoalPage::onEditSubGoal);
    connect(m_deleteSubGoalButton, &QPushButton::clicked, this, &GoalPage::onDeleteSubGoal);
    connect(m_subGoalTable, &QTableWidget::itemDoubleClicked, this,
            [this](QTableWidgetItem *) { onEditSubGoal(); });
    connect(m_subGoalTable, &QTableWidget::itemSelectionChanged,
            this, &GoalPage::updateActionStates);
}

void GoalPage::refresh() {
    if (!m_goalService) {
        return;
    }
    const int keepId = selectedGoalId();
    refreshGoalList(keepId);
    updateSummary();
    refreshDetail();
    updateActionStates();
}

void GoalPage::refreshGoalList(int preferredGoalId) {
    m_updating = true;
    m_goalList->clear();

    const QList<Goal> goals = m_goalService->getAllGoals();
    const QDate today = QDate::currentDate();
    int preferredRow = -1;
    for (int row = 0; row < goals.size(); ++row) {
        const Goal &goal = goals.at(row);
        const int percent = qRound(m_goalService->getGoalProgress(goal.getId(), today) * 100.0);
        const QString text = QString("%1  ·  %2  ·  %3%")
                                 .arg(goal.getTitle(),
                                      Goal::importanceName(goal.getImportance()),
                                      QString::number(percent));
        auto *item = new QListWidgetItem(text, m_goalList);
        item->setData(Qt::UserRole, goal.getId());
        item->setToolTip(goal.getDescription().isEmpty() ? goal.getTitle() : goal.getDescription());
        if (goal.getId() == preferredGoalId) {
            preferredRow = row;
        }
    }
    m_updating = false;

    if (m_goalList->count() > 0) {
        m_goalList->setCurrentRow(preferredRow >= 0 ? preferredRow : 0);
    }
}

void GoalPage::refreshDetail() {
    const int goalId = selectedGoalId();
    Goal goal;
    if (goalId <= 0 || !m_goalService || !m_goalService->getGoalById(goalId, &goal)) {
        m_goalTitleLabel->setText("还没有选中目标");
        m_goalMetaLabel->setText("在左侧新建一个长期目标，再往下添加可执行的子目标");
        m_goalDescLabel->clear();
        m_progressBar->setValue(0);
        m_subGoalTable->setRowCount(0);
        return;
    }

    m_goalTitleLabel->setText(goal.getTitle());

    QString meta = QString("重要性 %1（%2） · %3")
                       .arg(goal.getImportance())
                       .arg(Goal::importanceName(goal.getImportance()))
                       .arg(Goal::statusName(goal.getStatus()));
    if (goal.getTargetDate().isValid()) {
        const qint64 days = QDate::currentDate().daysTo(goal.getTargetDate());
        meta += QString(" · 截止 %1").arg(goal.getTargetDate().toString("yyyy-MM-dd"));
        meta += days >= 0 ? QString("（剩 %1 天）").arg(days)
                          : QString("（已逾期 %1 天）").arg(-days);
    }
    m_goalMetaLabel->setText(meta);

    m_goalDescLabel->setText(goal.getDescription().isEmpty() ? "（暂无描述）" : goal.getDescription());

    const QDate today = QDate::currentDate();
    const double progress = m_goalService->getGoalProgress(goalId, today);
    m_progressBar->setValue(qRound(progress * 100.0));

    //子目标表格：进度全部由日志算出来，这里只读
    const QList<SubGoal> subGoals = m_goalService->getSubGoalsByGoal(goalId);
    m_subGoalTable->setRowCount(0);
    for (const SubGoal &subGoal : subGoals) {
        const int row = m_subGoalTable->rowCount();
        m_subGoalTable->insertRow(row);

        auto *titleItem = new QTableWidgetItem(subGoal.getTitle());
        titleItem->setData(Qt::UserRole, subGoal.getId());
        m_subGoalTable->setItem(row, 0, titleItem);

        m_subGoalTable->setItem(row, 1, new QTableWidgetItem(SubGoal::periodName(subGoal.getPeriod())));

        m_subGoalTable->setItem(row, 2, new QTableWidgetItem(
            QString("%1 %2").arg(SubGoal::formatValue(subGoal.getTargetValue()), subGoal.getUnit())));

        const double done = m_goalService->getSubGoalCompleted(subGoal, today);
        const double subProgress = m_goalService->getSubGoalProgress(subGoal, today);
        auto *progressItem = new QTableWidgetItem(
            QString("%1 / %2 %3（%4%）")
                .arg(SubGoal::formatValue(done),
                     SubGoal::formatValue(subGoal.getTargetValue()),
                     subGoal.getUnit())
                .arg(qRound(subProgress * 100.0)));
        progressItem->setForeground(subProgress >= 1.0 ? QColor("#2E7D32") : QColor("#555B63"));
        m_subGoalTable->setItem(row, 3, progressItem);

        m_subGoalTable->setItem(row, 4, new QTableWidgetItem(subGoal.isAutoLog() ? "是" : "—"));
    }
}

void GoalPage::updateSummary() {
    if (!m_goalService) {
        return;
    }
    const QList<Goal> goals = m_goalService->getAllGoals();
    int subGoalCount = 0;
    for (const Goal &goal : goals) {
        subGoalCount += m_goalService->getSubGoalsByGoal(goal.getId()).size();
    }
    m_statsLabel->setText(QString("进行中 %1 个目标 ｜ 共 %2 个子目标")
                              .arg(m_goalService->getActiveGoalCount())
                              .arg(subGoalCount));

    Goal top;
    double progress = 0.0;
    if (m_goalService->getTopPriorityGoal(&top, &progress)) {
        m_focusLabel->setText(QString("今天最该投入：%1（当前 %2%）")
                                  .arg(top.getTitle())
                                  .arg(qRound(progress * 100.0)));
    } else {
        m_focusLabel->setText("今天最该投入：暂无，先给某个目标添加一个可度量的子目标");
    }
}

int GoalPage::selectedGoalId() const {
    QListWidgetItem *item = m_goalList ? m_goalList->currentItem() : nullptr;
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

int GoalPage::selectedSubGoalId() const {
    if (!m_subGoalTable) {
        return -1;
    }
    const int row = m_subGoalTable->currentRow();
    if (row < 0) {
        return -1;
    }
    QTableWidgetItem *item = m_subGoalTable->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

void GoalPage::onGoalSelectionChanged() {
    if (m_updating) {
        return;
    }
    refreshDetail();
    updateActionStates();
}

void GoalPage::updateActionStates() {
    const bool hasGoal = selectedGoalId() > 0;
    const bool hasSubGoal = selectedSubGoalId() > 0;
    m_addSubGoalButton->setEnabled(hasGoal);
    m_editSubGoalButton->setEnabled(hasSubGoal);
    m_deleteSubGoalButton->setEnabled(hasSubGoal);
    m_editGoalButton->setEnabled(hasGoal);
    m_deleteGoalButton->setEnabled(hasGoal);
}

void GoalPage::onAddGoal() {
    if (!m_goalService) {
        return;
    }
    GoalDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const int newId = m_goalService->addGoal(dialog.goal());
    if (newId <= 0) {
        QMessageBox::warning(this, "提示", "新建目标失败，请稍后重试。");
        return;
    }
    //重建列表后把新目标选中，方便立刻加子目标
    refreshGoalList(newId);
    updateSummary();
    refreshDetail();
    updateActionStates();
    emit goalsChanged();
}

void GoalPage::onEditGoal() {
    const int goalId = selectedGoalId();
    Goal goal;
    if (goalId <= 0 || !m_goalService || !m_goalService->getGoalById(goalId, &goal)) {
        QMessageBox::information(this, "提示", "请先在左侧选中一个目标。");
        return;
    }
    GoalDialog dialog(this);
    dialog.setGoal(goal);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    if (!m_goalService->updateGoal(dialog.goal())) {
        QMessageBox::warning(this, "提示", "保存目标失败。");
        return;
    }
    refresh();
    emit goalsChanged();
}

void GoalPage::onDeleteGoal() {
    const int goalId = selectedGoalId();
    Goal goal;
    if (goalId <= 0 || !m_goalService || !m_goalService->getGoalById(goalId, &goal)) {
        QMessageBox::information(this, "提示", "请先在左侧选中一个目标。");
        return;
    }
    if (QMessageBox::question(this, "删除目标",
                              QString("确定删除目标「%1」吗？\n它的子目标会一起删除，"
                                      "但已经写下的日志会保留，只是不再关联子目标。")
                                  .arg(goal.getTitle()))
        != QMessageBox::Yes) {
        return;
    }
    if (!m_goalService->removeGoalById(goalId)) {
        QMessageBox::warning(this, "提示", "删除目标失败。");
        return;
    }
    refresh();
    emit goalsChanged();
}

void GoalPage::onAddSubGoal() {
    const int goalId = selectedGoalId();
    if (goalId <= 0 || !m_goalService) {
        QMessageBox::information(this, "提示", "请先在左侧选中一个目标。");
        return;
    }
    SubGoalDialog dialog(goalId, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const SubGoal subGoal = dialog.subGoal();
    if (m_goalService->addSubGoal(subGoal) <= 0) {
        QMessageBox::warning(this, "提示", "新增子目标失败。");
        return;
    }
    //开启了自动补建的子目标，立刻把今天的日志补出来
    if (subGoal.isAutoLog() && m_taskService) {
        m_taskService->ensureAutoLogsForDate(QDate::currentDate(), true);
        emit logsChanged();
    }
    refresh();
    emit goalsChanged();
}

void GoalPage::openSubGoalEditor(int subGoalId) {
    SubGoal subGoal;
    if (subGoalId <= 0 || !m_goalService || !m_goalService->getSubGoalById(subGoalId, &subGoal)) {
        QMessageBox::information(this, "提示", "请先选中一个子目标。");
        return;
    }
    SubGoalDialog dialog(subGoal.getGoalId(), this);
    dialog.setSubGoal(subGoal);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const SubGoal edited = dialog.subGoal();
    if (!m_goalService->updateSubGoal(edited)) {
        QMessageBox::warning(this, "提示", "保存子目标失败。");
        return;
    }
    if (edited.isAutoLog() && m_taskService) {
        m_taskService->ensureAutoLogsForDate(QDate::currentDate(), true);
        emit logsChanged();
    }
    refresh();
    emit goalsChanged();
}

void GoalPage::onEditSubGoal() {
    openSubGoalEditor(selectedSubGoalId());
}

void GoalPage::onDeleteSubGoal() {
    const int subGoalId = selectedSubGoalId();
    SubGoal subGoal;
    if (subGoalId <= 0 || !m_goalService || !m_goalService->getSubGoalById(subGoalId, &subGoal)) {
        QMessageBox::information(this, "提示", "请先选中一个子目标。");
        return;
    }
    if (QMessageBox::question(this, "删除子目标",
                              QString("确定删除子目标「%1」吗？\n已写的日志会保留，只是不再关联它。")
                                  .arg(subGoal.getTitle()))
        != QMessageBox::Yes) {
        return;
    }
    if (!m_goalService->removeSubGoalById(subGoalId)) {
        QMessageBox::warning(this, "提示", "删除子目标失败。");
        return;
    }
    refresh();
    emit goalsChanged();
}

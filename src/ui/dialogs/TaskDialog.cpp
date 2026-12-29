//
// Created by hhh on 2026/12/14.
//

#include "TaskDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "models/Goal.h"
#include "services/GoalService.h"

TaskDialog::TaskDialog(GoalService *goalService, QWidget *parent)
    : QDialog(parent)
    , m_goalService(goalService) {
    initUI();
}

void TaskDialog::initUI() {
    setWindowTitle("日志");
    setModal(true);
    setMinimumWidth(460);

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("例如：完成日志页面的数据存储");

    m_contentEdit = new QPlainTextEdit(this);
    m_contentEdit->setPlaceholderText("今天做了什么、遇到什么问题、下一步计划");
    m_contentEdit->setMinimumHeight(110);

    m_dateEdit = new QDateEdit(QDate::currentDate(), this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat("yyyy-MM-dd");

    m_completedBox = new QCheckBox("已完成", this);

    //关联子目标：一条日志最多挂一个子目标，避免一次完成同时给多个目标加进度
    m_subGoalCombo = new QComboBox(this);
    m_subGoalCombo->addItem("不关联子目标", 0);
    if (m_goalService) {
        QHash<int, QString> goalTitles;
        const QList<Goal> goals = m_goalService->getAllGoals();
        for (const Goal &goal : goals) {
            goalTitles.insert(goal.getId(), goal.getTitle());
        }
        m_subGoals = m_goalService->getAllSubGoals();
        for (const SubGoal &subGoal : m_subGoals) {
            const QString goalTitle = goalTitles.value(subGoal.getGoalId());
            m_subGoalCombo->addItem(goalTitle.isEmpty()
                                        ? subGoal.getTitle()
                                        : QString("%1 · %2").arg(goalTitle, subGoal.getTitle()),
                                    subGoal.getId());
        }
    }

    m_amountSpin = new QDoubleSpinBox(this);
    m_amountSpin->setRange(0.0, 100000.0);
    m_amountSpin->setDecimals(1);
    m_amountSpin->setValue(1.0);
    m_amountSpin->setToolTip("这条日志为子目标贡献的数值，例如锻炼 15 分钟就填 15");

    //截止时间：默认不设，勾选后才参与自动排序
    m_hasDueTimeBox = new QCheckBox("设置截止时间", this);
    m_dueTimeEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(6 * 3600), this);
    m_dueTimeEdit->setCalendarPopup(true);
    m_dueTimeEdit->setDisplayFormat("yyyy-MM-dd HH:mm");
    m_dueTimeEdit->setEnabled(false);
    connect(m_hasDueTimeBox, &QCheckBox::toggled, m_dueTimeEdit, &QDateTimeEdit::setEnabled);

    auto *dueLayout = new QHBoxLayout();
    dueLayout->setSpacing(8);
    dueLayout->addWidget(m_hasDueTimeBox);
    dueLayout->addWidget(m_dueTimeEdit, 1);

    //预计工时：0 显示为“未估算”，自动排序时排在有估时的任务之后
    m_estimatedSpin = new QDoubleSpinBox(this);
    m_estimatedSpin->setRange(0.0, 720.0);
    m_estimatedSpin->setDecimals(1);
    m_estimatedSpin->setSingleStep(0.5);
    m_estimatedSpin->setSuffix(" 小时");
    m_estimatedSpin->setSpecialValueText("未估算");
    m_estimatedSpin->setValue(0.0);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->addRow("标题", m_titleEdit);
    form->addRow("内容", m_contentEdit);
    form->addRow("日期", m_dateEdit);
    form->addRow("关联子目标", m_subGoalCombo);
    form->addRow("本条数值", m_amountSpin);
    form->addRow("截止时间", dueLayout);
    form->addRow("预计工时", m_estimatedSpin);
    form->addRow(QString(), m_completedBox);

    connect(m_subGoalCombo, &QComboBox::currentIndexChanged,
            this, [this](int) { onSubGoalChanged(); });

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText("保存");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");

    //标题为空时不允许保存，其他字段都允许为空
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        if (m_titleEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "提示", "标题不能为空。");
            m_titleEdit->setFocus();
            return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(12);
    layout->addLayout(form);
    layout->addWidget(buttons);

    setStyleSheet(R"(
        QLineEdit, QPlainTextEdit, QDateEdit, QDateTimeEdit, QComboBox, QDoubleSpinBox {
            background: #FFFFFF;
            border: 1px solid #DCDFE6;
            border-radius: 8px;
            padding: 6px 10px;
            color: #2C2C2C;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QDateEdit:focus, QDateTimeEdit:focus,
        QComboBox:focus, QDoubleSpinBox:focus {
            border-color: #2F6FED;
        }
        QDialogButtonBox QPushButton {
            min-width: 78px;
            padding: 7px 14px;
            border-radius: 8px;
            border: 1px solid #DCDFE6;
            background: #FFFFFF;
            color: #333333;
        }
        QDialogButtonBox QPushButton:hover {
            border-color: #2F6FED;
            color: #2F6FED;
        }
    )");
}

//切换子目标时，数值框的单位和默认值跟着变
void TaskDialog::onSubGoalChanged() {
    const int subGoalId = m_subGoalCombo->currentData().toInt();
    for (const SubGoal &subGoal : m_subGoals) {
        if (subGoal.getId() != subGoalId) {
            continue;
        }
        m_amountSpin->setSuffix(QString(" %1").arg(subGoal.getUnit()));
        //新建时按周期给一个合理默认值：每天型一条日志就代表整天的目标
        if (m_taskId <= 0) {
            m_amountSpin->setValue(subGoal.getPeriod() == SubGoal::Period::Daily
                                       ? subGoal.getTargetValue()
                                       : 1.0);
        }
        return;
    }
    m_amountSpin->setSuffix(QString());
    if (m_taskId <= 0) {
        m_amountSpin->setValue(1.0);
    }
}

void TaskDialog::setTask(const Task &task) {
    m_taskId = task.getId();
    m_titleEdit->setText(task.getTitle());
    m_contentEdit->setPlainText(task.getDescription());
    m_dateEdit->setDate(task.getLogDate().isValid() ? task.getLogDate() : QDate::currentDate());
    m_completedBox->setChecked(task.isCompleted());

    //先切下拉框（可能触发默认值），再把真实数值覆盖回去
    const int index = m_subGoalCombo->findData(task.getSubGoalId());
    m_subGoalCombo->setCurrentIndex(index >= 0 ? index : 0);
    m_amountSpin->setValue(task.getAmount());

    const bool hasDueTime = task.getDueTime().isValid();
    m_hasDueTimeBox->setChecked(hasDueTime);
    if (hasDueTime) {
        m_dueTimeEdit->setDateTime(task.getDueTime());
    }
    m_estimatedSpin->setValue(task.getEstimatedHours());
}

Task TaskDialog::task() const {
    Task task(m_titleEdit->text().trimmed(), m_contentEdit->toPlainText().trimmed());
    task.setId(m_taskId);
    task.setCompleted(m_completedBox->isChecked());
    task.setLogDate(m_dateEdit->date());
    task.setSubGoalId(m_subGoalCombo->currentData().toInt());
    task.setAmount(m_amountSpin->value());
    task.setDueTime(m_hasDueTimeBox->isChecked() ? m_dueTimeEdit->dateTime() : QDateTime());
    task.setEstimatedHours(m_estimatedSpin->value());
    return task;
}

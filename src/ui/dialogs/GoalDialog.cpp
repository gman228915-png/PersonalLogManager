//
// Created by hhh on 2026/12/21.
//

#include "GoalDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

GoalDialog::GoalDialog(QWidget *parent)
    : QDialog(parent) {
    initUI();
}

void GoalDialog::initUI() {
    setWindowTitle("长期目标");
    setModal(true);
    setMinimumWidth(460);

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("例如：培养一个好身材");

    m_descriptionEdit = new QPlainTextEdit(this);
    m_descriptionEdit->setPlaceholderText("为什么想达成它、达成后是什么样子");
    m_descriptionEdit->setMinimumHeight(90);

    //重要性只影响排序和“今天最该投入”的推荐，不参与进度计算
    m_importanceCombo = new QComboBox(this);
    for (int importance = 1; importance <= 5; ++importance) {
        m_importanceCombo->addItem(QString("%1 · %2").arg(importance).arg(Goal::importanceName(importance)),
                                   importance);
    }
    m_importanceCombo->setCurrentIndex(2); //默认“3 · 重要”

    m_statusCombo = new QComboBox(this);
    m_statusCombo->addItem(Goal::statusName(Goal::Status::Active), static_cast<int>(Goal::Status::Active));
    m_statusCombo->addItem(Goal::statusName(Goal::Status::Achieved), static_cast<int>(Goal::Status::Achieved));
    m_statusCombo->addItem(Goal::statusName(Goal::Status::Abandoned), static_cast<int>(Goal::Status::Abandoned));

    m_hasTargetDateBox = new QCheckBox("设置截止日期", this);
    m_targetDateEdit = new QDateEdit(QDate::currentDate().addMonths(3), this);
    m_targetDateEdit->setCalendarPopup(true);
    m_targetDateEdit->setDisplayFormat("yyyy-MM-dd");
    m_targetDateEdit->setEnabled(false);
    connect(m_hasTargetDateBox, &QCheckBox::toggled, m_targetDateEdit, &QDateEdit::setEnabled);

    auto *dateLayout = new QHBoxLayout();
    dateLayout->setSpacing(8);
    dateLayout->addWidget(m_hasTargetDateBox);
    dateLayout->addWidget(m_targetDateEdit, 1);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->addRow("目标名称", m_titleEdit);
    form->addRow("描述", m_descriptionEdit);
    form->addRow("重要性", m_importanceCombo);
    form->addRow("状态", m_statusCombo);
    form->addRow("截止日期", dateLayout);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText("保存");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");

    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        if (m_titleEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "提示", "目标名称不能为空。");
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
        QLineEdit, QPlainTextEdit, QDateEdit, QComboBox {
            background: #FFFFFF;
            border: 1px solid #DCDFE6;
            border-radius: 8px;
            padding: 6px 10px;
            color: #2C2C2C;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QDateEdit:focus, QComboBox:focus {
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

void GoalDialog::setGoal(const Goal &goal) {
    m_goalId = goal.getId();
    m_titleEdit->setText(goal.getTitle());
    m_descriptionEdit->setPlainText(goal.getDescription());

    const int importanceIndex = m_importanceCombo->findData(goal.getImportance());
    if (importanceIndex >= 0) {
        m_importanceCombo->setCurrentIndex(importanceIndex);
    }
    const int statusIndex = m_statusCombo->findData(static_cast<int>(goal.getStatus()));
    if (statusIndex >= 0) {
        m_statusCombo->setCurrentIndex(statusIndex);
    }

    const bool hasTargetDate = goal.getTargetDate().isValid();
    m_hasTargetDateBox->setChecked(hasTargetDate);
    if (hasTargetDate) {
        m_targetDateEdit->setDate(goal.getTargetDate());
    }
}

Goal GoalDialog::goal() const {
    Goal goal;
    goal.setId(m_goalId);
    goal.setTitle(m_titleEdit->text().trimmed());
    goal.setDescription(m_descriptionEdit->toPlainText().trimmed());
    goal.setImportance(m_importanceCombo->currentData().toInt());
    goal.setStatus(static_cast<Goal::Status>(m_statusCombo->currentData().toInt()));
    goal.setTargetDate(m_hasTargetDateBox->isChecked() ? m_targetDateEdit->date() : QDate());
    return goal;
}

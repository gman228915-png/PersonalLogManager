//
// Created by hhh on 2026/12/21.
//

#include "SubGoalDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

SubGoalDialog::SubGoalDialog(int goalId, QWidget *parent)
    : QDialog(parent)
    , m_goalId(goalId) {
    initUI();
}

void SubGoalDialog::initUI() {
    setWindowTitle("子目标");
    setModal(true);
    setMinimumWidth(440);

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText("例如：每天锻炼 15 分钟");

    m_periodCombo = new QComboBox(this);
    m_periodCombo->addItem(SubGoal::periodName(SubGoal::Period::Daily),
                           static_cast<int>(SubGoal::Period::Daily));
    m_periodCombo->addItem(SubGoal::periodName(SubGoal::Period::Weekly),
                           static_cast<int>(SubGoal::Period::Weekly));
    m_periodCombo->addItem(SubGoal::periodName(SubGoal::Period::Total),
                           static_cast<int>(SubGoal::Period::Total));

    m_targetSpin = new QDoubleSpinBox(this);
    m_targetSpin->setRange(0.1, 100000.0);
    m_targetSpin->setDecimals(1);
    m_targetSpin->setValue(1.0);
    m_targetSpin->setToolTip("一个周期内要达成的数值，例如每天 15 分钟就填 15");

    m_unitEdit = new QLineEdit(QStringLiteral("次"), this);
    m_unitEdit->setPlaceholderText("次 / 分钟 / 杯");
    m_unitEdit->setMaximumWidth(120);

    m_autoLogBox = new QCheckBox("当天没有日志时自动补一条", this);
    m_autoLogBox->setToolTip("勾选后，打开今天会自动生成一条未完成的日志，勾上就算达标");

    connect(m_periodCombo, &QComboBox::currentIndexChanged,
            this, [this](int) { onPeriodChanged(); });

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->addRow("子目标", m_titleEdit);
    form->addRow("度量周期", m_periodCombo);
    form->addRow("目标值", m_targetSpin);
    form->addRow("单位", m_unitEdit);
    form->addRow(QString(), m_autoLogBox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText("保存");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");

    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        if (m_titleEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "提示", "子目标名称不能为空。");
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
        QLineEdit, QComboBox, QDoubleSpinBox {
            background: #FFFFFF;
            border: 1px solid #DCDFE6;
            border-radius: 8px;
            padding: 6px 10px;
            color: #2C2C2C;
        }
        QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus {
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

void SubGoalDialog::onPeriodChanged() {
    //自动补建只对“每天”周期有意义，其他周期自动关掉，避免语义混乱
    const bool daily = m_periodCombo->currentData().toInt()
                       == static_cast<int>(SubGoal::Period::Daily);
    m_autoLogBox->setEnabled(daily);
    if (!daily) {
        m_autoLogBox->setChecked(false);
    }
}

void SubGoalDialog::setSubGoal(const SubGoal &subGoal) {
    m_subGoalId = subGoal.getId();
    if (subGoal.getGoalId() > 0) {
        m_goalId = subGoal.getGoalId();
    }
    m_titleEdit->setText(subGoal.getTitle());
    const int periodIndex = m_periodCombo->findData(static_cast<int>(subGoal.getPeriod()));
    if (periodIndex >= 0) {
        m_periodCombo->setCurrentIndex(periodIndex);
    }
    m_targetSpin->setValue(subGoal.getTargetValue());
    m_unitEdit->setText(subGoal.getUnit());
    m_autoLogBox->setChecked(subGoal.isAutoLog());
    onPeriodChanged();
}

SubGoal SubGoalDialog::subGoal() const {
    SubGoal subGoal(m_goalId, m_titleEdit->text().trimmed());
    subGoal.setId(m_subGoalId);
    subGoal.setPeriod(static_cast<SubGoal::Period>(m_periodCombo->currentData().toInt()));
    subGoal.setTargetValue(m_targetSpin->value());
    subGoal.setUnit(m_unitEdit->text().trimmed());
    subGoal.setAutoLog(m_autoLogBox->isChecked());
    return subGoal;
}

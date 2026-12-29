//
// Created by hhh on 2026/12/21.
//

#ifndef PROJECT_SUBGOALDIALOG_H
#define PROJECT_SUBGOALDIALOG_H

#include <QDialog>

#include "models/SubGoal.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;

//新建 / 编辑一个子目标（可度量规则）
class SubGoalDialog : public QDialog {
    Q_OBJECT
public:
    //子目标必须属于一个目标，goalId 由外层传入
    explicit SubGoalDialog(int goalId, QWidget *parent = nullptr);
    ~SubGoalDialog() override = default;

    //编辑模式：把已有子目标填进控件
    void setSubGoal(const SubGoal &subGoal);

    //取出用户填写的结果（自动带上 id 和所属目标）
    SubGoal subGoal() const;

private:
    void initUI();
    //周期变化时决定“自动补建”是否可用
    void onPeriodChanged();

    int m_goalId = 0;
    int m_subGoalId = 0;
    QLineEdit *m_titleEdit = nullptr;
    QComboBox *m_periodCombo = nullptr;
    QDoubleSpinBox *m_targetSpin = nullptr;
    QLineEdit *m_unitEdit = nullptr;
    QCheckBox *m_autoLogBox = nullptr;
};

#endif //PROJECT_SUBGOALDIALOG_H

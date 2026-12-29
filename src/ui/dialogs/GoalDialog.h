//
// Created by hhh on 2026/12/21.
//

#ifndef PROJECT_GOALDIALOG_H
#define PROJECT_GOALDIALOG_H

#include <QDialog>

#include "models/Goal.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QPlainTextEdit;

//新建 / 编辑一个长期目标
class GoalDialog : public QDialog {
    Q_OBJECT
public:
    explicit GoalDialog(QWidget *parent = nullptr);
    ~GoalDialog() override = default;

    //编辑模式：把已有目标填进控件
    void setGoal(const Goal &goal);

    //取出用户填写的结果（自动带上原来的 id）
    Goal goal() const;

private:
    void initUI();

    int m_goalId = 0;
    QLineEdit *m_titleEdit = nullptr;
    QPlainTextEdit *m_descriptionEdit = nullptr;
    QComboBox *m_importanceCombo = nullptr;
    QComboBox *m_statusCombo = nullptr;
    QCheckBox *m_hasTargetDateBox = nullptr;
    QDateEdit *m_targetDateEdit = nullptr;
};

#endif //PROJECT_GOALDIALOG_H

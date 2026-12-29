//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASKDIALOG_H
#define PROJECT_TASKDIALOG_H

#include <QDialog>
#include <QList>

#include "models/SubGoal.h"
#include "models/Task.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDateTimeEdit;
class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;
class GoalService;

//新建 / 编辑一条日志的统一弹窗
class TaskDialog : public QDialog {
    Q_OBJECT
public:
    //目标服务用来填充“关联子目标”下拉框，不拥有
    explicit TaskDialog(GoalService *goalService, QWidget *parent = nullptr);
    ~TaskDialog() override = default;

    //编辑模式：把已有记录填进控件
    void setTask(const Task &task);

    //取出用户填写的结果（自动带上原来的 id）
    Task task() const;

private:
    void initUI();
    //子目标下拉框变化时同步单位、默认数值
    void onSubGoalChanged();

    GoalService *m_goalService = nullptr;
    QList<SubGoal> m_subGoals;
    QLineEdit *m_titleEdit = nullptr;
    QPlainTextEdit *m_contentEdit = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QCheckBox *m_completedBox = nullptr;
    QComboBox *m_subGoalCombo = nullptr;
    QDoubleSpinBox *m_amountSpin = nullptr;
    QCheckBox *m_hasDueTimeBox = nullptr;
    QDateTimeEdit *m_dueTimeEdit = nullptr;
    QDoubleSpinBox *m_estimatedSpin = nullptr;
    int m_taskId = 0;
};

#endif //PROJECT_TASKDIALOG_H

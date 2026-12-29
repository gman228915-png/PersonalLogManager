//
// Created by hhh on 2026/12/21.
//

#ifndef PROJECT_GOALPAGE_H
#define PROJECT_GOALPAGE_H

#include <QWidget>

class QFrame;
class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;
class QTableWidget;
class GoalService;
class TaskService;

//目标管理界面：左侧长期目标列表，右侧目标详情 + 子目标表格
//进度全部由日志派生，这里只负责展示，不提供手工改进度的入口
class GoalPage : public QWidget {
    Q_OBJECT
public:
    explicit GoalPage(TaskService *taskService, GoalService *goalService,
                      QWidget *parent = nullptr);
    ~GoalPage() override = default;

    //重新读取目标、子目标和进度
    void refresh();

signals:
    //目标或子目标变化后通知外层
    void goalsChanged();
    //自动补建产生了新日志，每日日志页需要刷新
    void logsChanged();

private slots:
    void onAddGoal();
    void onEditGoal();
    void onDeleteGoal();
    void onAddSubGoal();
    void onEditSubGoal();
    void onDeleteSubGoal();
    void onGoalSelectionChanged();
    void updateActionStates();

private:
    void initUI();
    void initStyle();
    void initConnections();

    //重建左侧目标列表，尽量保持原来的选中项
    void refreshGoalList(int preferredGoalId);
    //按当前选中的目标刷新右侧详情
    void refreshDetail();
    void updateSummary();

    //当前选中的目标 id，没有返回 -1
    int selectedGoalId() const;
    //当前选中的子目标 id，没有返回 -1
    int selectedSubGoalId() const;
    //编辑某个子目标并保存，taskId <= 0 表示新建
    void openSubGoalEditor(int subGoalId);

    TaskService *m_taskService = nullptr;
    GoalService *m_goalService = nullptr;

    //顶部
    QLabel *m_statsLabel = nullptr;
    QLabel *m_focusLabel = nullptr;
    //左侧目标列表
    QListWidget *m_goalList = nullptr;
    QPushButton *m_addGoalButton = nullptr;
    QPushButton *m_editGoalButton = nullptr;
    QPushButton *m_deleteGoalButton = nullptr;
    //右侧目标详情
    QLabel *m_goalTitleLabel = nullptr;
    QLabel *m_goalMetaLabel = nullptr;
    QLabel *m_goalDescLabel = nullptr;
    QProgressBar *m_progressBar = nullptr;
    //子目标表格与按钮
    QTableWidget *m_subGoalTable = nullptr;
    QPushButton *m_addSubGoalButton = nullptr;
    QPushButton *m_editSubGoalButton = nullptr;
    QPushButton *m_deleteSubGoalButton = nullptr;

    //重建列表时屏蔽选中变化，避免重复刷新
    bool m_updating = false;
};

#endif //PROJECT_GOALPAGE_H

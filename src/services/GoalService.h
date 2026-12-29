//
// Created by hhh on 2026/12/21.
//

#ifndef PROJECT_GOALSERVICE_H
#define PROJECT_GOALSERVICE_H

#include <QDate>
#include <QList>

#include "models/Goal.h"
#include "models/SubGoal.h"

//目标服务：目标与子目标的增删改查，以及“由日志派生出来”的进度
//进度一律现算，不在表里存字段，避免和日志数据对不上
class GoalService {
public:
    GoalService() = default;

    //长期目标
    //新增目标，返回新 id，失败返回 0
    int addGoal(const Goal &goal);
    bool updateGoal(const Goal &goal);
    //删除目标：子目标级联删除，日志只断开关联（ON DELETE SET NULL）
    bool removeGoalById(int id);
    //全部目标：进行中优先，其次重要性从高到低
    QList<Goal> getAllGoals() const;
    bool getGoalById(int id, Goal *goal) const;
    int getActiveGoalCount() const;

    //子目标
    int addSubGoal(const SubGoal &subGoal);
    bool updateSubGoal(const SubGoal &subGoal);
    bool removeSubGoalById(int id);
    QList<SubGoal> getSubGoalsByGoal(int goalId) const;
    QList<SubGoal> getAllSubGoals() const;
    bool getSubGoalById(int id, SubGoal *subGoal) const;

    //进度：0.0 ~ 1.0
    //子目标进度 = 周期内已完成日志的数值合计 ÷ 目标值
    double getSubGoalProgress(const SubGoal &subGoal, const QDate &today) const;
    //周期内已完成日志的数值合计，用于显示“15 / 15 分钟”
    double getSubGoalCompleted(const SubGoal &subGoal, const QDate &today) const;
    //目标进度 = 其下所有子目标进度的平均值
    double getGoalProgress(int goalId, const QDate &today) const;

    //今天最该投入的目标：重要性 ×（1 - 进度）最大者，没有可执行子目标时返回 false
    bool getTopPriorityGoal(Goal *goal, double *progress) const;
};

#endif //PROJECT_GOALSERVICE_H

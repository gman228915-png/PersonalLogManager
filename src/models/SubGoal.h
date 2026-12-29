//
// Created by hhh on 2026/12/21.
//

#ifndef PROJECT_SUBGOAL_H
#define PROJECT_SUBGOAL_H

#include <QDate>
#include <QString>

//子目标：挂在某个长期目标下的“可度量规则”
//例：每天锻炼 15 分钟 = 周期“每天” + 目标值 15 + 单位“分钟”
class SubGoal {
public:
    //度量周期：决定进度的统计范围，也决定到期后进度回零
    enum class Period {
        Daily,  //每天：只看今天
        Weekly, //每周：看本周（周一到周日）
        Total   //累计：从开始到现在
    };

    SubGoal() = default;

    //带参构造：所属目标 + 名称
    SubGoal(int goalId, const QString &title);

    int getId() const;
    void setId(int id);

    int getGoalId() const;
    void setGoalId(int goalId);

    QString getTitle() const;
    void setTitle(const QString &title);

    Period getPeriod() const;
    void setPeriod(Period period);

    //周期内要达成的数值，必须大于 0，否则进度无法计算
    double getTargetValue() const;
    void setTargetValue(double targetValue);

    //单位：次 / 分钟 / 杯 … 只用于显示
    QString getUnit() const;
    void setUnit(const QString &unit);

    //是否在当天没有日志时自动补一条（只对“每天”周期生效）
    bool isAutoLog() const;
    void setAutoLog(bool autoLog);

    int getSortOrder() const;
    void setSortOrder(int sortOrder);

    static QString periodName(Period period);

    //把周期换算成日期区间；Total 时 from/to 都返回无效日期
    static void periodRange(Period period, const QDate &today, QDate *from, QDate *to);

    //数值显示：去掉多余的小数位，15.0 显示成 15
    static QString formatValue(double value);

private:
    int m_id = 0;
    int m_goalId = 0;
    QString m_title;
    Period m_period = Period::Daily;
    double m_targetValue = 1.0;
    QString m_unit = QStringLiteral("次");
    bool m_autoLog = false;
    int m_sortOrder = 0;
};

#endif //PROJECT_SUBGOAL_H

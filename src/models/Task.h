//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASK_H
#define PROJECT_TASK_H

#include <QDate>
#include <QDateTime>
#include <QString>

class Task {
public:
    //优先级颜色枚举
    enum class UrgencyColor {
        None,
        Red,     // 高紧急度视觉提示
        Orange,  // 次高紧急度视觉提示
        Yellow,  // 中等紧急度视觉提示
        Green,   // 较低紧急度视觉提示
        Gray     // 低紧急度视觉提示
    };

    //默认构造：颜色为 None，表示不显示颜色
    Task();

    //带参构造：名称、描述（用户自定义字段）、颜色
    Task(const QString &title,
         const QString &description = QString(),
         UrgencyColor urgencyColor = UrgencyColor::None);

    //任务 id
    int getId() const;
    void setId(int id);

    //任务名称
    QString getTitle() const;
    void setTitle(const QString &title);

    //任务描述（作为用户自己编辑的字段，也就是日志内容）
    QString getDescription() const;
    void setDescription(const QString &description);

    //任务状态：完成 / 未完成
    bool isCompleted() const;
    void setCompleted(bool completed);

    //紧急程度颜色
    UrgencyColor getUrgencyColor() const;
    void setUrgencyColor(UrgencyColor urgencyColor);

    //所属日期：每日日志按天归档，一条记录只属于一天
    QDate getLogDate() const;
    void setLogDate(const QDate &logDate);

    //关联的子目标 id，0 表示没挂到任何子目标上
    //挂上之后这条日志的完成状态和数值会自动累计到子目标进度
    int getSubGoalId() const;
    void setSubGoalId(int subGoalId);

    //本条日志为子目标贡献的数值，默认 1（例如“锻炼 15 分钟”里就是 15）
    double getAmount() const;
    void setAmount(double amount);

    //截止时间：无效表示不设截止
    QDateTime getDueTime() const;
    void setDueTime(const QDateTime &dueTime);

    //预计工时（小时），0 表示未估算
    double getEstimatedHours() const;
    void setEstimatedHours(double estimatedHours);

    //是否已逾期：未完成，且截止时间早于 now
    bool isOverdue(const QDateTime &now = QDateTime::currentDateTime()) const;

    //是否有颜色；无颜色时 getColorHex()/getColorName() 返回空字符串
    bool hasColor() const;
    QString getColorHex() const;
    QString getColorName() const;

    //颜色优先级由排序自动决定：第 1 条最高（红），依次向下，不交给用户设置
    static UrgencyColor urgencyForRank(int rank);
    static QString colorHexForRank(int rank);
    static QString colorNameForRank(int rank);

private:
    int m_id = 0;
    QString m_title;
    QString m_description;
    bool m_completed = false;
    UrgencyColor m_urgencyColor = UrgencyColor::None;
    QDate m_logDate;
    int m_subGoalId = 0;
    double m_amount = 1.0;
    QDateTime m_dueTime;
    double m_estimatedHours = 0.0;
};

#endif //PROJECT_TASK_H

//
// Created by hhh on 2026/12/21.
//

#ifndef PROJECT_GOAL_H
#define PROJECT_GOAL_H

#include <QDate>
#include <QString>

//长期目标：只描述“方向和重要性”，本身不直接执行
//进度不存字段，全部由子目标聚合得到，避免和日志对不上
class Goal {
public:
    //目标状态
    enum class Status {
        Active,   //进行中
        Achieved, //已达成
        Abandoned //已放弃
    };

    Goal() = default;

    //带参构造：名称 + 重要性（1..5）
    explicit Goal(const QString &title, int importance = 3);

    int getId() const;
    void setId(int id);

    QString getTitle() const;
    void setTitle(const QString &title);

    QString getDescription() const;
    void setDescription(const QString &description);

    //重要性 1..5：只用于排序、推荐“今天最该投入”，不参与目标内部进度计算
    int getImportance() const;
    void setImportance(int importance);

    Status getStatus() const;
    void setStatus(Status status);

    //截止日期：无效表示不设截止
    QDate getTargetDate() const;
    void setTargetDate(const QDate &targetDate);

    int getSortOrder() const;
    void setSortOrder(int sortOrder);

    static QString importanceName(int importance);
    static QString statusName(Status status);

private:
    int m_id = 0;
    QString m_title;
    QString m_description;
    int m_importance = 3;
    Status m_status = Status::Active;
    QDate m_targetDate;
    int m_sortOrder = 0;
};

#endif //PROJECT_GOAL_H

//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASKPAGE_H
#define PROJECT_TASKPAGE_H

#include <QDate>
#include <QHash>
#include <QWidget>

class QListWidget;
class QListWidgetItem;
class QPoint;
class QVariantAnimation;
class SlideOffsetDelegate;
class TaskService;

//日志列表控件：只负责某一天的显示与交互，数据全部来自 TaskService
class TaskPage : public QWidget {
    Q_OBJECT
public:
    //后端服务由外部注入，TaskPage 只持有指针、不负责释放
    explicit TaskPage(TaskService *service, QWidget *parent = nullptr);
    ~TaskPage() override = default;

    //切换到某一天并刷新列表
    void setDate(const QDate &date);
    QDate date() const;

    //重新从数据库拉取并显示
    void refreshTaskList();

public slots:
    //在列表末尾新建一行空白记录并直接进入编辑（双击空白处或“＋ 添加日志”）
    void addTask();

    //按“未完成 → 截止时间 → 预计工时”的规则把当天日志重排并落库
    void autoSortCurrentDate();

signals:
    //数据变化后通知外层（日志管理页需要重新统计）
    void tasksChanged();

private slots:
    //右键菜单：只保留删除
    void showContextMenu(const QPoint &pos);
    //勾选框 / 标题的修改同步回数据库
    void onItemChanged(QListWidgetItem *item);
    //拖拽结束后，把界面顺序同步回数据库，并播放归位动画
    void syncOrderFromList();

private:
    void initUI();
    void initConnections();

    //列表项统一的可编辑标记：可拖动、可编辑，但不做“放置目标”，
    //这样拖动只能插入到两行之间，不会把原来的任务覆盖掉
    Qt::ItemFlags itemFlags() const;

    //按当前顺序刷新优先级颜色：第 1 条红、第 2 条橙、第 3 条黄，依次向下
    void applyPriorityColors();
    //拖动结束后让每一行从旧位置平滑滑到新位置
    void startSlideAnimation(const QHash<int, int> &oldRows);

    //捕获列表空白区域的双击（新建）和拖拽开始/结束
    bool eventFilter(QObject *watched, QEvent *event) override;

    //业务层对象（不拥有）
    TaskService *m_taskService = nullptr;
    //界面控件
    QListWidget *m_taskList = nullptr;
    //拖动动画
    SlideOffsetDelegate *m_delegate = nullptr;
    QVariantAnimation *m_slideAnimation = nullptr;
    QHash<int, int> m_rowsBeforeDrag; // 拖动前每条日志 id → 行号
    //当前显示的日期
    QDate m_date = QDate::currentDate();
    //刷新列表时屏蔽 itemChanged，避免死循环
    bool m_updating = false;
};

#endif //PROJECT_TASKPAGE_H

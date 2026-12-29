//
// Created by hhh on 2026/12/15.
//

#ifndef PROJECT_LOGMANAGERWIDGET_H
#define PROJECT_LOGMANAGERWIDGET_H

#include <QDate>
#include <QPixmap>
#include <QWidget>

class QLabel;
class QMouseEvent;
class QPushButton;
class TaskPage;
class TaskService;

//每日日志窗口内容：贴纸背景 + 某一天的日志列表（无系统标题栏，可直接拖动窗口）
class LogManagerWidget : public QWidget {
    Q_OBJECT
public:
    //后端服务由外层（MainWindow）注入，本窗口只持有指针
    explicit LogManagerWidget(TaskService *service, QWidget *parent = nullptr);
    ~LogManagerWidget() override = default;

    //设置背景图片
    void setBackgroundImage(const QString &imagePath);

    //重新从数据库刷新（外部切换日期后调用）
    void refresh();

protected:
    //绘制背景图片
    void paintEvent(QPaintEvent *event) override;
    //无边框窗口：在空白处按住左键可以拖动整个窗口
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void showPreviousDay();
    void showNextDay();
    void showToday();

private:
    void initUI();
    void initStyle();
    void initConnection();

    //切换日期并同步标题、列表
    void shiftDate(int days);
    void updateHeader();

    //业务层对象（不拥有）
    TaskService *m_taskService = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_dateLabel = nullptr;
    QPushButton *m_prevButton = nullptr;
    QPushButton *m_nextButton = nullptr;
    QPushButton *m_todayButton = nullptr;
    //一键按截止时间/工时重排当天日志（自动排序雏形）
    QPushButton *m_sortButton = nullptr;
    TaskPage *m_taskPage = nullptr;
    QDate m_date = QDate::currentDate();
    QPixmap m_background;
};

#endif //PROJECT_LOGMANAGERWIDGET_H

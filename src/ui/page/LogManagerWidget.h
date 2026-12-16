//
// Created by hhh on 2026/12/15.
//

#ifndef PROJECT_LOGMANAGERWIDGET_H
#define PROJECT_LOGMANAGERWIDGET_H
#include <QWidget>
#include <QPixmap>
//前向声明
class QLabel;
class QPushButton;
class QMouseEvent;
class TaskPage;

class LogManagerWidget : public QWidget{
Q_OBJECT
    public:
    explicit LogManagerWidget(QWidget *parent = nullptr);
    ~LogManagerWidget() override = default;

    //设置背景图片
    void setBackgroundImage(const QString &imagePath);
    protected:
    //绘制背景图片
    void paintEvent(QPaintEvent *event)override;

    //双击空白区域
    void mousePressEvent(QMouseEvent *event)override;
    private:
    void initUI();
    void initStyle();
    void initConnection();
private:
    QLabel *m_titleLabel;
    QPushButton *add_button;
    TaskPage *m_taskPage;
    QPixmap  m_background;
};


#endif //PROJECT_LOGMANAGERWIDGET_H
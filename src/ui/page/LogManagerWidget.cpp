//
// Created by hhh on 2026/12/15.
//

#include "LogManagerWidget.h"
#include "TaskPage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QPainter>
#include <QMessageBox>
#include <QMouseEvent>



LogManagerWidget::LogManagerWidget(QWidget *parent) :QWidget(parent),
        m_titleLabel(nullptr),
        add_button(nullptr),
        m_taskPage(nullptr)

{
        initUI();
        initStyle();
        initConnection();

}


void LogManagerWidget::initUI() {
        //1.设置整体布局
        QVBoxLayout *mainLayout = new QVBoxLayout(this);
        //设置控件边框与整体布局的边框的距离
        mainLayout->setContentsMargins(25, 20, 25, 20);
        mainLayout->setSpacing(15);//设置控件内间距
        //2.顶部标题区域
        QHBoxLayout *topLayout = new QHBoxLayout();

        m_titleLabel = new QLabel("今日待办",this);
        m_titleLabel->setObjectName("titleLabel");

        add_button = new QPushButton("+ 添加任务",this);
        add_button->setObjectName("add_button");
        topLayout->addWidget(m_titleLabel);
        topLayout->addStretch();//将标题和按钮推到最左和最右，相当于弹簧
        topLayout->addWidget(add_button);

        mainLayout->addLayout(topLayout);

        //3.嵌入任务页面（滚动区域与任务列表交由TaskPage管理）
        m_taskPage = new TaskPage(this);
        m_taskPage->setObjectName("taskPage");
        mainLayout->addWidget(m_taskPage);



}



void LogManagerWidget::initStyle() {
        setStyleSheet(R"(
        QLabel#titleLabel {
            color: black;
            font-size: 24px;
            font-weight: bold;
            background: transparent;
        }

        QPushButton#add_button {
            background-color: rgba(255, 255, 255, 210);
            color: #444444;
            border: none;
            border-radius: 12px;
            padding: 9px 18px;
            font-size: 14px;
        }

        QPushButton#add_button:hover {
            background-color: white;
        }

        QScrollArea {
            background: transparent;
            border: none;
        }

        QWidget#logContentWidget {
            background: transparent;
        }

        QScrollBar:vertical {
            background: rgba(255, 255, 255, 40);
            width: 7px;
            margin: 0px;
            border-radius: 3px;
        }

        QScrollBar::handle:vertical {
            background: rgba(255, 255, 255, 150);
            min-height: 30px;
            border-radius: 3px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )");
}

void LogManagerWidget::initConnection() {
    // 若希望顶部“+ 添加任务”按钮直接触发 TaskPage 的添加流程，
    // 可在 TaskPage 中将 addTask() 设为 public slot 并在此连接：
    // connect(add_button,&QPushButton::clicked,m_taskPage,&TaskPage::addTask);
}


void LogManagerWidget::setBackgroundImage(const QString &imagePath)
{
    QPixmap pixmap(imagePath);
    if (pixmap.isNull()) {
        QMessageBox::warning(this,"背景图片","图片加载失败，请检查图片路径。");
    return;
    }
    m_background = pixmap;
    update();
}

void LogManagerWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    if (!m_background.isNull()) {
        //保持比例放大，铺满整个Widget
        QPixmap scaled = m_background.scaled(
                                            size(),
                                            Qt::KeepAspectRatioByExpanding,
                                            Qt::SmoothTransformation);
        //居中裁剪
        int x = (scaled.width()-width())/2;
        int y = (scaled.height()-height())/2;

        painter.drawPixmap(0,0,scaled,x,y,width(),height());

    }else {
        //暂时没有背景图片时使用默认颜色
        painter.fillRect(rect(),QColor("#777777"));
    }
}

void LogManagerWidget::mousePressEvent(QMouseEvent *event) {

    QWidget::mousePressEvent(event);
}



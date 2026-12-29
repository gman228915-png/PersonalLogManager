//
// Created by hhh on 2026/12/15.
//

#include "LogManagerWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWindow>

#include "services/TaskService.h"
#include "ui/page/TaskPage.h"

LogManagerWidget::LogManagerWidget(TaskService *service, QWidget *parent)
    : QWidget(parent)
    , m_taskService(service) {
    initUI();
    initStyle();
    initConnection();
    updateHeader();
}

void LogManagerWidget::initUI() {
    //小窗口：整体边距收紧
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(14, 10, 14, 12);
    mainLayout->setSpacing(6);

    //1.第一行：标题（日志管理统一从托盘打开，这里不再放按钮）
    auto *titleLayout = new QHBoxLayout();
    titleLayout->setSpacing(6);

    m_titleLabel = new QLabel("每日日志", this);
    m_titleLabel->setObjectName("titleLabel");

    titleLayout->addWidget(m_titleLabel);
    titleLayout->addStretch();
    mainLayout->addLayout(titleLayout);

    //2.第二行：日期切换
    auto *dateLayout = new QHBoxLayout();
    dateLayout->setSpacing(6);

    m_prevButton = new QPushButton("‹", this);
    m_prevButton->setObjectName("navButton");
    m_prevButton->setToolTip("前一天");

    m_dateLabel = new QLabel(this);
    m_dateLabel->setObjectName("dateLabel");

    m_nextButton = new QPushButton("›", this);
    m_nextButton->setObjectName("navButton");
    m_nextButton->setToolTip("后一天");

    m_todayButton = new QPushButton("今天", this);
    m_todayButton->setObjectName("todayButton");

    m_sortButton = new QPushButton("自动排序", this);
    m_sortButton->setObjectName("todayButton");
    m_sortButton->setToolTip("未完成优先，其次按截止时间、预计工时排序");

    dateLayout->addWidget(m_prevButton);
    dateLayout->addWidget(m_dateLabel);
    dateLayout->addWidget(m_nextButton);
    dateLayout->addWidget(m_todayButton);
    dateLayout->addStretch();
    dateLayout->addWidget(m_sortButton);
    mainLayout->addLayout(dateLayout);

    //3.日志列表
    m_taskPage = new TaskPage(m_taskService, this);
    mainLayout->addWidget(m_taskPage, 1);
}

void LogManagerWidget::initStyle() {
    setStyleSheet(R"(
        QLabel#titleLabel {
            color: #2F2A20;
            font-size: 19px;
            font-weight: bold;
            background: transparent;
        }

        QLabel#dateLabel {
            color: #4A4438;
            font-size: 12px;
            background: transparent;
        }

        QPushButton#navButton {
            background-color: rgba(255, 255, 255, 190);
            color: #444444;
            border: none;
            border-radius: 8px;
            padding: 0px 7px;
            font-size: 14px;
        }

        QPushButton#navButton:hover {
            background-color: white;
        }

        QPushButton#todayButton {
            background-color: rgba(255, 255, 255, 160);
            color: #444444;
            border: none;
            border-radius: 8px;
            padding: 3px 9px;
            font-size: 11px;
        }

        QPushButton#todayButton:hover {
            background-color: white;
        }

        QListWidget#logList {
            background: rgba(255, 255, 255, 150);
            border: none;
            border-radius: 10px;
            padding: 5px;
            outline: none;
            color: #2F2A20;
            font-size: 12px;
        }

        QListWidget#logList::item {
            padding: 5px 5px;
        }

        QListWidget#logList::item:selected {
            background: rgba(255, 255, 255, 235);
            color: #1F1B14;
        }

        QScrollBar:vertical {
            background: rgba(255, 255, 255, 40);
            width: 6px;
            margin: 0px;
            border-radius: 3px;
        }

        QScrollBar::handle:vertical {
            background: rgba(255, 255, 255, 150);
            min-height: 24px;
            border-radius: 3px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )");
}

void LogManagerWidget::initConnection() {
    connect(m_prevButton, &QPushButton::clicked, this, &LogManagerWidget::showPreviousDay);
    connect(m_nextButton, &QPushButton::clicked, this, &LogManagerWidget::showNextDay);
    connect(m_todayButton, &QPushButton::clicked, this, &LogManagerWidget::showToday);
    connect(m_sortButton, &QPushButton::clicked, m_taskPage, &TaskPage::autoSortCurrentDate);
}

void LogManagerWidget::showPreviousDay() {
    shiftDate(-1);
}

void LogManagerWidget::showNextDay() {
    shiftDate(1);
}

void LogManagerWidget::showToday() {
    m_date = QDate::currentDate();
    updateHeader();
}

void LogManagerWidget::shiftDate(int days) {
    m_date = m_date.addDays(days);
    updateHeader();
}

void LogManagerWidget::updateHeader() {
    //标题固定显示“每日日志”，日期单独放在后面（小窗口用短格式）
    m_titleLabel->setText(QStringLiteral("每日日志"));
    const QLocale chinese(QLocale::Chinese, QLocale::China);
    m_dateLabel->setText(chinese.toString(m_date, QStringLiteral("M月d日 ddd")));
    m_taskPage->setDate(m_date);
}

void LogManagerWidget::refresh() {
    updateHeader();
}

void LogManagerWidget::setBackgroundImage(const QString &imagePath) {
    QPixmap pixmap(imagePath);
    if (pixmap.isNull()) {
        QMessageBox::warning(this, "背景图片", "图片加载失败，请检查图片路径。");
        return;
    }
    m_background = pixmap;
    update();
}

//无边框窗口：按住空白处拖动整个窗口
void LogManagerWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        if (QWindow *handle = window()->windowHandle()) {
            handle->startSystemMove();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void LogManagerWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    //整块贴纸做成圆角，并按一定透明度绘制，圆角外的部分保持透明
    const int radius = 18;
    QPainterPath clipPath;
    clipPath.addRoundedRect(QRectF(rect()), radius, radius);
    painter.setClipPath(clipPath);

    if (!m_background.isNull()) {
        //保持比例放大，铺满整个Widget
        QPixmap scaled = m_background.scaled(size(),
                                             Qt::KeepAspectRatioByExpanding,
                                             Qt::SmoothTransformation);
        //居中裁剪
        int x = (scaled.width() - width()) / 2;
        int y = (scaled.height() - height()) / 2;
        painter.setOpacity(0.9);
        painter.drawPixmap(0, 0, scaled, x, y, width(), height());
        painter.setOpacity(1.0);
    } else {
        //暂时没有背景图片时使用默认颜色
        QColor fallback("#777777");
        fallback.setAlpha(230);
        painter.fillRect(rect(), fallback);
    }
}

#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>

#include "database/DatabaseManager.h"
#include "ui/MainWindow.h"

namespace {
//程序图标：亮黄圆角方块里写一个 D，同时作为托盘图标
QIcon buildAppIcon() {
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor("#F7DE45"));
    painter.setPen(QColor("#E0C42C"));
    painter.drawRoundedRect(QRectF(3, 3, 58, 58), 14, 14);

    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(34);
    painter.setFont(font);
    painter.setPen(QColor("#3A3325"));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, QStringLiteral("D"));
    return QIcon(pixmap);
}
}

int main(int argc, char *argv[]) {
    //1.创建Qt应用程序对象
    QApplication a(argc, argv);
    a.setApplicationName("Daily Record");
    a.setApplicationDisplayName("Daily Record");
    a.setWindowIcon(buildAppIcon());
    //收进托盘后没有可见窗口也不退出，退出统一走托盘菜单
    a.setQuitOnLastWindowClosed(false);

    //2.先打开 SQLite（首次运行会自动建库建表），两个界面都靠它读写数据
    if (!DatabaseManager::instance().open()) {
        QMessageBox::critical(nullptr, "数据库错误",
                              "无法打开本地 SQLite 数据库，程序即将退出。");
        return 1;
    }

    //3.只显示每日日志这一个窗口，日志管理窗口由托盘菜单调出
    MainWindow w;
    w.show();
    return a.exec();
}

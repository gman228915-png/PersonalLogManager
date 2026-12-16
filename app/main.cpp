#include <QApplication>
#include <QPushButton>
#include <QWidget>
#include <QLabel>
#include <QDebug>
#include <QVBoxLayout>
#include <QObject>
#include "models/Task.h"
#include "services/TaskService.h"
#include "ui/page/TaskPage.h"
#include "ui/page/LogManagerWidget.h"
#define Q_0
int main(int argc, char *argv[]) {
    //1.创建Qt应用程序对象
    QApplication a(argc, argv);
#ifdef Q_O
    //2.创建主窗口
    QWidget w;
    w.setWindowTitle("Person Manager");
    w.resize(800, 600);
    //3.创建标题
    QLabel *titile = new QLabel("日志管理");

    //4.创建按钮
    QPushButton *button = new QPushButton("点击测试");

    //5.创建垂直布局
    QVBoxLayout *layout = new QVBoxLayout(&w);
    layout->addWidget(titile);
    layout->addWidget(button);

    //6.连接点击事件
    QObject::connect(button,&QPushButton::clicked,[&]() {
       titile->setText("按钮点击成功");//修改title的字体状态
        qDebug()<<"personal Manager测试成功";
    });
    //7.显示窗口
    w.show();
#endif

#ifdef Q_1
    Task task("学习Qt","完成个人事务系统");

    qDebug()<<"任务名称："<<task.getTitle();
    qDebug()<<"任务描述："<<task.getDescriptiom();
    qDebug()<<"完成状态："<<task.isCompleted();

    task.setCompleted(true);
    qDebug()<<"修改后的完成状态："<<task.isCompleted();
    return 0;

#endif

#ifdef Q_TaskService
    //创建任务管理对象
    TaskService service;
    //1.添加任务
    Task task1("学习Qt","学习Qt基础知识");
    Task task2("完成项目","完成PersonalManager");
    service.addTask(task1);
    service.addTask(task2);

    qDebug()<<"当前任务数量"<<service.getTaskCount();
    //2.查询任务
    QList<Task> tasks = service.getAllTasks();

    for (const Task &task:tasks) {
        qDebug()<<"任务名称："<<task.getTitle();
        qDebug()<<"任务描述："<<task.getDescription();
    }

    //3.修改任务
    Task newTask("学习C++","学习C++面向对象");
    service.updateTask(0,newTask);
    qDebug()<<"修改后的第一个任务"
    <<service.getAllTasks()[0].getTitle();

    //4.删除任务
    service.removeTask(1);
    qDebug()<<"删除后的任务数量："
            <<service.getTaskCount();
    return 0;

#endif

#ifdef Q_TaskListWidget
    //创建任务界面
    TaskPage page;
    //设置窗口大小
    page.resize(600,400);
    //显示窗口
    page.show();
#endif

// #ifdef Q_logWidget
    LogManagerWidget w;
    w.resize(600,500);
    //加载背景图片
    w.setBackgroundImage(":/images/src/resources/images/sticky_note.png");
    //显示窗口
    w.show();
    return a.exec();

// #endif
    return QApplication::exec();
}
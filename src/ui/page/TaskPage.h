//
// Created by hhh on 2026/12/14.
//

#ifndef PROJECT_TASKPAGE_H
#define PROJECT_TASKPAGE_H
#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <services/TaskService.h>

class TaskPage:public QWidget {
    Q_OBJECT
public:
    explicit  TaskPage(QWidget *parent = nullptr);
    ~TaskPage()override =default;

    //用于刷新任务列表（外部切换页面或数据变更后也可调用）
    void refreshTaskList();

private slots:
    //添加任务
    void addTask();
    //删除任务
    void deleteTask();

    void onTaskItemClicked(QListWidgetItem *item);

private:
    void initUI();
    void initConnections();

    //业务层对象（任务管理）
    TaskService m_taskService;
    //界面控件
    QLabel *m_tiltleLabel_task;
    QListWidget *m_taskList;
    QPushButton *m_addbutton;
    QPushButton *m_deletebutton;
};


#endif //PROJECT_TASKPAGE_H
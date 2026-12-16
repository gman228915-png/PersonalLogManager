//
// Created by hhh on 2026/12/14.
//

#include "TaskPage.h"

TaskPage::TaskPage(QWidget *parent) :QWidget(parent)
,m_tiltleLabel_task(nullptr)
,m_taskList(nullptr)
,m_addbutton(nullptr)
,m_deletebutton(nullptr)
{
   initUI();
    initConnections();
    refreshTaskList();
}

void TaskPage::initUI() {
    //1.设置页面标题
    m_tiltleLabel_task = new QLabel("任务管理",this);
    //创建任务列表
    m_taskList = new QListWidget(this);
    //3.创建操作按钮
    m_addbutton = new QPushButton("添加任务",this);
    m_deletebutton = new QPushButton("删除任务",this);
    //4.按钮水平布局
    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(m_addbutton);
    buttonLayout->addWidget(m_deletebutton);
    //5,页面垂直布局
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_tiltleLabel_task);
    mainLayout->addWidget(m_taskList);
    mainLayout->addLayout(buttonLayout);
    setLayout(mainLayout);
}

void TaskPage::initConnections() {
connect(m_addbutton,&QPushButton::clicked,this,&TaskPage::addTask);
    connect(m_deletebutton,&QPushButton::clicked,this,&TaskPage::deleteTask);
    connect(m_taskList,&QListWidget::itemClicked,this,&TaskPage::onTaskItemClicked);
}


//刷新任务列表
void TaskPage::refreshTaskList() {
    m_taskList->clear();
    const QList<Task> tasks = m_taskService.getAllTasks();
    for (int i = 0; i < tasks.size(); ++i) {
        const Task &task = tasks.at(i);

        auto *item = new QListWidgetItem(task.getTitle(),m_taskList);
        item->setData(Qt::UserRole,i);
        // 后续 Task.h 补充 isCompleted() / getPriority() 后，可在此同步显示勾选框与紧急程度：
        // item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        // item->setCheckState(task.isCompleted() ? Qt::Checked : Qt::Unchecked);
    }
}

void TaskPage::addTask() {
    bool ok = false;
    QString title = QInputDialog::getText(this,
    "添加任务",
    "请输入任务名称",
    QLineEdit::Normal,
    "",
    &ok
    );
    if (!ok||title.trimmed().isEmpty()) {
        return;
    }
    // 业务规则交给 TaskService 处理；若后续有紧急程度/完成状态字段，可在此一并传入
    Task task(title.trimmed(),"");
    m_taskService.addTask(task);
    refreshTaskList();
}

void TaskPage::deleteTask() {
    int index = m_taskList->currentRow();
    if (index<0) {
        QMessageBox::warning(this,"提示","请先选择一个任务：");
        return;
    }
    m_taskService.removeTask(index);
    refreshTaskList();
}

void TaskPage::onTaskItemClicked(QListWidgetItem *item) {
    if (!item) {
        return;
    }
    const int index = item->data(Qt::UserRole).toInt();
    Q_UNUSED(index);

    //后续在TaskService中实现
    // toggleCompleted(index) 或 updateTask(...) 后，在这里调用并 refreshTaskList()
}



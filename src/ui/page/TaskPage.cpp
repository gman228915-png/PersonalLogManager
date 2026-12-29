//
// Created by hhh on 2026/12/14.
//

#include "TaskPage.h"

#include <QAbstractItemDelegate>
#include <QColor>
#include <QEasingCurve>
#include <QEvent>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "services/TaskService.h"

//列表项委托：按行偏移绘制，用来做拖动后的归位动画
class SlideOffsetDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    //行号 → 当前这一行要额外偏移的像素（动画期间才有值）
    QHash<int, int> rowOffsets;

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override {
        QStyleOptionViewItem shifted(option);
        const int offset = rowOffsets.value(index.row(), 0);
        if (offset != 0) {
            shifted.rect.translate(0, offset);
        }
        QStyledItemDelegate::paint(painter, shifted, index);
    }
};

TaskPage::TaskPage(TaskService *service, QWidget *parent)
    : QWidget(parent)
    , m_taskService(service) {
    initUI();
    initConnections();
    refreshTaskList();
}

void TaskPage::initUI() {
    //1.日志列表：支持长按拖动调整顺序，双击原地编辑
    m_taskList = new QListWidget(this);
    m_taskList->setObjectName("logList");
    m_taskList->setDragDropMode(QAbstractItemView::InternalMove);
    m_taskList->setDefaultDropAction(Qt::MoveAction);
    m_taskList->setDropIndicatorShown(true);        // 显示插入位置的横线
    m_taskList->setDragDropOverwriteMode(false);    // 插入而不是覆盖
    m_taskList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_taskList->setTextElideMode(Qt::ElideRight);
    m_taskList->setWordWrap(false);
    m_taskList->setUniformItemSizes(true);
    m_taskList->setFrameShape(QFrame::NoFrame);
    //双击 / F2 直接在行内编辑标题
    m_taskList->setEditTriggers(QAbstractItemView::DoubleClicked
                                | QAbstractItemView::EditKeyPressed);
    //2.右键菜单（只用于删除）
    m_taskList->setContextMenuPolicy(Qt::CustomContextMenu);
    //3.拖动后的归位动画委托
    m_delegate = new SlideOffsetDelegate(this);
    m_taskList->setItemDelegate(m_delegate);

    //4.列表常驻显示，即使当天没有日志也能直接双击空白处新建
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(8);
    mainLayout->addWidget(m_taskList, 1);
}

void TaskPage::initConnections() {
    //右键菜单
    connect(m_taskList, &QListWidget::customContextMenuRequested,
            this, &TaskPage::showContextMenu);
    //标题、勾选状态的修改都从 itemChanged 统一同步
    connect(m_taskList, &QListWidget::itemChanged,
            this, &TaskPage::onItemChanged);
    //编辑结束（回车或 Esc）后清理没输入内容的空行
    connect(m_delegate, &QAbstractItemDelegate::closeEditor, this,
            [this](QWidget *, QAbstractItemDelegate::EndEditHint) {
                m_updating = true;
                for (int row = m_taskList->count() - 1; row >= 0; --row) {
                    QListWidgetItem *item = m_taskList->item(row);
                    if (item->data(Qt::UserRole).toInt() <= 0
                        && item->text().trimmed().isEmpty()) {
                        delete m_taskList->takeItem(row);
                    }
                }
                m_updating = false;
            });
    //双击空白区域新建
    m_taskList->viewport()->installEventFilter(this);
}

Qt::ItemFlags TaskPage::itemFlags() const {
    //关键点：不加 Qt::ItemIsDropEnabled。
    //加了以后拖到某一行上会变成“覆盖”，去掉后只能插到两行之间，做到纯排序
    return Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsUserCheckable
           | Qt::ItemIsDragEnabled | Qt::ItemIsEditable;
}

void TaskPage::setDate(const QDate &date) {
    m_date = date.isValid() ? date : QDate::currentDate();
    refreshTaskList();
}

QDate TaskPage::date() const {
    return m_date;
}

//刷新列表（数据来自数据库，按当天的排序号显示）
void TaskPage::refreshTaskList() {
    if (!m_taskService) {
        return;
    }
    //先给“每天自动补建”的子目标补上今天的日志，再读列表
    m_taskService->ensureAutoLogsForDate(m_date);

    m_updating = true;
    m_taskList->clear();
    if (m_delegate) {
        m_delegate->rowOffsets.clear();
    }

    const QList<Task> tasks = m_taskService->getTasksByDate(m_date);
    for (const Task &task : tasks) {
        //列表里只显示标题，其余信息放进 tooltip（内容/截止时间/工时都在日志管理页编辑）
        auto *item = new QListWidgetItem(task.getTitle(), m_taskList);
        //用 id 做稳定定位，不用行号（拖动排序后行号会错位）
        item->setData(Qt::UserRole, task.getId());

        QStringList tipLines;
        if (!task.getDescription().isEmpty()) {
            tipLines << task.getDescription();
        }
        if (task.getDueTime().isValid()) {
            tipLines << QString("截止：%1").arg(task.getDueTime().toString("yyyy-MM-dd HH:mm"));
        }
        if (task.getEstimatedHours() > 0.0) {
            tipLines << QString("预计工时：%1 小时").arg(task.getEstimatedHours(), 0, 'f', 1);
        }
        if (task.isOverdue()) {
            tipLines << "已逾期";
        }
        item->setToolTip(tipLines.isEmpty() ? task.getTitle() : tipLines.join('\n'));

        item->setFlags(itemFlags());
        item->setCheckState(task.isCompleted() ? Qt::Checked : Qt::Unchecked);
    }

    applyPriorityColors();
    m_updating = false;
}

//颜色优先级不由用户设置，按当前排序自动生成：越靠上优先级越高
void TaskPage::applyPriorityColors() {
    const bool wasUpdating = m_updating;
    m_updating = true;
    for (int row = 0; row < m_taskList->count(); ++row) {
        QColor color(Task::colorHexForRank(row));
        color.setAlpha(55);
        m_taskList->item(row)->setBackground(color);
    }
    m_updating = wasUpdating;
}

//在列表末尾新建一行空白记录并直接进入编辑
void TaskPage::addTask() {    if (!m_taskService) {
        return;
    }
    //先清掉上一次没输入内容就放弃的空行，保证列表里最多只有一个待编辑行
    m_updating = true;
    for (int row = m_taskList->count() - 1; row >= 0; --row) {
        QListWidgetItem *old = m_taskList->item(row);
        if (old->data(Qt::UserRole).toInt() <= 0 && old->text().trimmed().isEmpty()) {
            delete m_taskList->takeItem(row);
        }
    }
    //构造新行时会触发 itemChanged，这里先屏蔽，避免被误判成“空标题删除”
    auto *item = new QListWidgetItem(QString(), m_taskList);
    //id 先留 0，等用户输入标题后再入库拿真实 id
    item->setData(Qt::UserRole, 0);
    item->setFlags(itemFlags());
    item->setCheckState(Qt::Unchecked);
    m_updating = false;

    m_taskList->setCurrentItem(item);
    m_taskList->scrollToItem(item);

    //直接进入行内编辑，用户输入完按回车就完成新增
    m_taskList->editItem(item);
}

//自动排序：未完成 → 截止时间早的 → 预计工时短的，排序结果直接落库
void TaskPage::autoSortCurrentDate() {
    if (!m_taskService) {
        return;
    }
    if (!m_taskService->autoSortDate(m_date)) {
        return;
    }
    refreshTaskList();
    emit tasksChanged();
}

//标题 / 勾选状态变化后同步到数据库
void TaskPage::onItemChanged(QListWidgetItem *item) {
    if (m_updating || !item || !m_taskService) {
        return;
    }
    const int id = item->data(Qt::UserRole).toInt();
    const QString title = item->text().trimmed();

    //新建行没输入内容：直接丢弃这一行，不写库
    if (title.isEmpty() && id <= 0) {
        m_updating = true;
        delete m_taskList->takeItem(m_taskList->row(item));
        m_updating = false;
        return;
    }
    //已有记录被清空：不允许空标题，恢复成原来的标题
    if (title.isEmpty()) {
        Task task;
        if (m_taskService->getTaskById(id, &task)) {
            m_updating = true;
            item->setText(task.getTitle());
            m_updating = false;
        }
        return;
    }

    if (id <= 0) {
        //首次输入标题：真正插入数据库，并回填 id
        Task task(title);
        task.setLogDate(m_date);
        task.setCompleted(item->checkState() == Qt::Checked);
        const int newId = m_taskService->addTask(task);
        if (newId > 0) {
            m_updating = true;
            item->setData(Qt::UserRole, newId);
            m_updating = false;
        }
    } else {
        //已有记录：标题或完成状态有变化就整体更新一次
        Task task;
        if (m_taskService->getTaskById(id, &task)) {
            const bool completed = item->checkState() == Qt::Checked;
            if (task.getTitle() != title || task.isCompleted() != completed) {
                task.setTitle(title);
                task.setCompleted(completed);
                m_taskService->updateTask(task);
            }
        }
    }
    emit tasksChanged();
}

//右键菜单：只剩删除
void TaskPage::showContextMenu(const QPoint &pos) {
    if (!m_taskService) {
        return;
    }
    QListWidgetItem *item = m_taskList->itemAt(pos);
    if (!item) {
        return;
    }
    const int id = item->data(Qt::UserRole).toInt();
    Task task;
    task.setTitle(item->text());
    if (id > 0) {
        m_taskService->getTaskById(id, &task);
    }

    QMenu menu(this);
    QAction *deleteAction = menu.addAction("删除");
    if (menu.exec(m_taskList->viewport()->mapToGlobal(pos)) != deleteAction) {
        return;
    }
    if (QMessageBox::question(this, "删除日志",
                              QString("确定删除「%1」吗？").arg(task.getTitle()))
        != QMessageBox::Yes) {
        return;
    }
    m_updating = true;
    if (id > 0) {
        m_taskService->removeTaskById(id);
    }
    delete m_taskList->takeItem(m_taskList->row(item));
    m_updating = false;

    applyPriorityColors();
    emit tasksChanged();
}

//拖拽结束后：把界面顺序写回数据库，并让每一行平滑滑到新位置
void TaskPage::syncOrderFromList() {
    if (m_updating || !m_taskService) {
        return;
    }
    QList<int> orderedIds;
    orderedIds.reserve(m_taskList->count());
    for (int row = 0; row < m_taskList->count(); ++row) {
        const int id = m_taskList->item(row)->data(Qt::UserRole).toInt();
        if (id > 0) {
            orderedIds.append(id);
        }
    }
    m_taskService->reorderByIds(orderedIds);

    applyPriorityColors();
    startSlideAnimation(m_rowsBeforeDrag);
    emit tasksChanged();
}

void TaskPage::startSlideAnimation(const QHash<int, int> &oldRows) {
    if (oldRows.isEmpty() || m_taskList->count() == 0 || !m_delegate) {
        return;
    }
    const int rowHeight = m_taskList->count() > 0
                              ? m_taskList->visualItemRect(m_taskList->item(0)).height()
                              : 0;
    if (rowHeight <= 0) {
        return;
    }

    //每一行的起始偏移 = (拖动前的行号 - 现在的行号) × 行高
    QHash<int, int> startOffsets;
    for (int row = 0; row < m_taskList->count(); ++row) {
        const int id = m_taskList->item(row)->data(Qt::UserRole).toInt();
        const int oldRow = oldRows.value(id, row);
        const int delta = (oldRow - row) * rowHeight;
        if (delta != 0) {
            startOffsets.insert(row, delta);
        }
    }
    if (startOffsets.isEmpty()) {
        return;
    }

    if (!m_slideAnimation) {
        m_slideAnimation = new QVariantAnimation(this);
        m_slideAnimation->setDuration(220);
        m_slideAnimation->setEasingCurve(QEasingCurve::OutCubic);
    }
    m_slideAnimation->stop();
    disconnect(m_slideAnimation, nullptr, this, nullptr);

    //动画进度 1 → 0，偏移量按比例收缩到 0，看起来就是“滑回自己的位置”
    connect(m_slideAnimation, &QVariantAnimation::valueChanged, this,
            [this, startOffsets](const QVariant &value) {
                const qreal ratio = value.toReal();
                QHash<int, int> offsets;
                for (auto it = startOffsets.constBegin(); it != startOffsets.constEnd(); ++it) {
                    offsets.insert(it.key(), qRound(it.value() * ratio));
                }
                m_delegate->rowOffsets = offsets;
                m_taskList->viewport()->update();
            });
    connect(m_slideAnimation, &QVariantAnimation::finished, this, [this]() {
        m_delegate->rowOffsets.clear();
        m_taskList->viewport()->update();
    });

    m_slideAnimation->setStartValue(1.0);
    m_slideAnimation->setEndValue(0.0);
    m_slideAnimation->start();
}

//列表空白区域双击新建；拖动开始前记录旧行号，松开后同步顺序
bool TaskPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_taskList->viewport()) {
        if (event->type() == QEvent::MouseButtonDblClick) {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            //只有双击空白处才新建，双击日志本身交给行内编辑
            if (mouseEvent->button() == Qt::LeftButton
                && m_taskList->itemAt(mouseEvent->position().toPoint()) == nullptr) {
                addTask();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            //在视图真正移动行之前记下每条日志原来在第几行
            m_rowsBeforeDrag.clear();
            for (int row = 0; row < m_taskList->count(); ++row) {
                const int id = m_taskList->item(row)->data(Qt::UserRole).toInt();
                if (id > 0) {
                    m_rowsBeforeDrag.insert(id, row);
                }
            }
            //等视图内部完成移动后再同步顺序
            QTimer::singleShot(0, this, &TaskPage::syncOrderFromList);
        }
    }
    return QWidget::eventFilter(watched, event);
}

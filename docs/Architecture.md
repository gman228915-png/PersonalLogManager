# Person Manager 项目架构分析

> 分析对象：`d:\Qt PersonManager\project`
> 分析方式：基于当前源码静态阅读（不含 build / cmake-build-debug 产物）
> 结论速览：项目按 **四层架构（UI → Service → Repository → Database）+ Models/Common** 搭好了目录骨架，但目前只有 **Task 这一条链路是真实可运行的（且是内存版）**，其余页签、仓储、数据库、日程、测试均为空壳或占位。

---

## 1. 项目概览

| 项目 | 内容 |
| --- | --- |
| 项目名 | project（CMake target 名，业务上叫 Person Manager / 个人事务管理） |
| 类型 | Qt Widgets 桌面应用（单可执行程序，非库拆分） |
| 语言/标准 | C++17 |
| 构建 | CMake（`cmake_minimum_required(VERSION 4.0)`，AUTOMOC / AUTORCC / AUTOUIC 全开） |
| Qt 版本 | Qt 6.5.3，mingw_64 工具链（在 CMake 里硬编码路径） |
| 依赖 | 仅 `Qt::Core`、`Qt::Gui`、`Qt::Widgets`，无 QtSql、无第三方库 |
| 持久化 | 目前 **无**（`DatabaseManager` 为空类，实际数据存在内存 `QList`） |
| 测试 | 有 `tests/` 目录，但测试文件为空、`tests/CmakeLists.txt` 文件名拼错且内容为空 |
| 文档 | `docs/` 下 3 个 md 文件存在但内容为空 |

---

## 2. 目录结构

```
project/
├── CMakeLists.txt              # 唯一的构建入口（测试源码被直接编进主程序）
├── resource.qrc                 # 资源：/images 前缀 + 便签背景图
├── readme.md                    # 空
├── app/                         # 应用层入口
│   ├── main.cpp                 # 真实入口（内含 4 段 #ifdef 实验代码）
│   ├── Application.h/.cpp       # 空壳类
├── src/
│   ├── common/                  # 公共基础设施（全部为空壳）
│   │   ├── Constants.h
│   │   ├── DateUtils.h
│   │   └── Result.h
│   ├── models/                  # 领域模型
│   │   ├── Task.h / Task.cpp    # 已实现（唯一完整的模型）
│   │   ├── Schedule.h           # 空壳
│   │   ├── Log.h                # 仅定义 struct Log（有编译错误）
│   │   └── enums/               # TaskStatus.h / TaskPriority.h 均为空壳
│   ├── services/                # 业务层
│   │   ├── TaskService.h/.cpp   # 已实现（内存 CRUD，按索引操作）
│   │   └── ScheduleService.h/.cpp # 空壳
│   ├── repositories/            # 数据访问层（全部空壳）
│   │   ├── TaskRepossitory.h/.cpp   # 注意类名拼写错误 Repossitory
│   │   └── ScheduleRepository.h/.cpp
│   ├── database/
│   │   └── DatabaseManager.h/.cpp  # 空壳，无 QtSql 依赖
│   ├── ui/
│   │   ├── MainWindow.h/.cpp    # 空壳（连 QWidget 都没继承）
│   │   ├── page/
│   │   │   ├── LogManagerWidget.h/.cpp  # 已实现，当前唯一真正启动的窗口
│   │   │   ├── TaskPage.h/.cpp          # 已实现，但未接入主界面
│   │   │   ├── SchedulePage.h           # 空壳
│   │   │   └── HomePage.h               # 空壳
│   │   ├── dialogs/
│   │   │   ├── TaskDialog.h/.cpp        # 空壳
│   │   │   └── ScheduleDialog.h/.cpp    # 空壳
│   │   └── resources/
│   │       ├── images/sticky_note.png
│   │       └── styles/main.qss          # 空文件（样式实际写在 LogManagerWidget 里）
├── tests/                       # 空壳
└── docs/                        # 空文档
```

---

## 3. 分层架构（设计意图）

项目目录严格按经典分层命名，依赖方向为自上而下单向依赖：

```
┌─────────────────────────────────────────────────────────┐
│ 表现层 UI                                                │
│  ui/MainWindow  ·  ui/page/*  ·  ui/dialogs/*            │
│  职责：布局、事件、QSS 样式、向 Service 发起调用          │
└───────────────────────────┬─────────────────────────────┘
                            │ 直接持有 Service 对象
┌───────────────────────────▼─────────────────────────────┐
│ 业务层 Service                                           │
│  TaskService · ScheduleService                           │
│  职责：业务规则、参数校验、组装领域模型                   │
└───────────────────────────┬─────────────────────────────┘
                            │ （设计上应调用 Repository）
┌───────────────────────────▼─────────────────────────────┐
│ 数据访问层 Repository                                    │
│  TaskRepository · ScheduleRepository                     │
│  职责：SQL / 结果集 ↔ 模型 的转换                         │
└───────────────────────────┬─────────────────────────────┘
                            │ （设计上应使用 DatabaseManager）
┌───────────────────────────▼─────────────────────────────┐
│ 数据层 Database                                          │
│  DatabaseManager                                         │
│  职责：连接管理、建表迁移、事务                           │
└─────────────────────────────────────────────────────────┘
         ▲ 横切：models/（领域模型）+ common/（工具与常量）
```

**关键事实：这条依赖链目前只落地了前两段，并且第二段绕过了后两段。**

- `TaskService` 内部直接使用 `QList<Task> m_tasks` 做增删改查，**完全没调用 `TaskRepository`**；
- `TaskRepository` / `ScheduleRepository` / `DatabaseManager` 三个类体都是空的（无成员、无方法、无 `QWidget`/`QObject` 继承）；
- 因此 Repository 与 Database 这两层当前只起"占位与命名约定"的作用，没有实际代码价值。

---

## 4. 模块实现状态

| 层 | 模块 | 状态 | 说明 |
| --- | --- | --- | --- |
| 入口 | `app/main.cpp` | ⚠️ 可用但混乱 | 4 段 `#ifdef` 实验分支，实际只跑 `LogManagerWidget` |
| 入口 | `app/Application` | ⬜ 空壳 | 未使用 |
| UI | `LogManagerWidget` | ✅ 已实现 | 便签背景 + 标题 + 滚动区 + 添加按钮（按钮仅弹提示框） |
| UI | `TaskPage` | ✅ 已实现 | 任务列表 + 添加/删除（用 `QInputDialog`，内存数据） |
| UI | `MainWindow` | ⬜ 空壳 | 普通 class，未继承 QWidget，无法作为主窗口 |
| UI | `HomePage` / `SchedulePage` | ⬜ 空壳 | 普通 class |
| UI | `TaskDialog` / `ScheduleDialog` | ⬜ 空壳 | 普通 class |
| 业务 | `TaskService` | ✅ 已实现 | 内存 CRUD，按 int 索引定位，无校验无持久化 |
| 业务 | `ScheduleService` | ⬜ 空壳 | — |
| 模型 | `Task` | ✅ 已实现 | title / description / completed 三字段 |
| 模型 | `Log` | ⚠️ 有缺陷 | 仅 struct；`#include <QDataTime>` 拼错，`text` 与 `content` 字段重复 |
| 模型 | `Schedule` | ⬜ 空壳 | — |
| 枚举 | `TaskStatus` / `TaskPriority` | ⬜ 空壳 | 空头文件，仅含 include guard |
| 数据访问 | `TaskRepossitory` | ⬜ 空壳 | 文件名与类名均拼写错误（Repossitory） |
| 数据访问 | `ScheduleRepository` | ⬜ 空壳 | — |
| 数据 | `DatabaseManager` | ⬜ 空壳 | 未引入 QtSql，无连接/建表逻辑 |
| 公共 | `Constants` / `DateUtils` / `Result` | ⬜ 空壳 | `Result.h` 设计意图应为统一返回结果，未实现 |
| 测试 | `TaskServiceTest` / `ScheduleServiceTest` | ⬜ 空壳 | 只有文件头注释；`tests/CmakeLists.txt` 拼写错误且为空 |
| 资源 | `sticky_note.png` + `resource.qrc` | ✅ 可用 | 通过 `:/images/src/resources/images/sticky_note.png` 访问 |
| 样式 | `main.qss` | ⬜ 空文件 | 样式内置在 `LogManagerWidget::initStyle()` 的 R"()" 中 |

图例：✅ 已实现 · ⚠️ 可运行但有缺陷 · ⬜ 空壳/未实现

---

## 5. 运行时启动流程

`app/main.cpp` 用预处理宏切换实验分支，**注意宏名不一致**：`#define Q_0` 与 `#ifdef Q_O`（数字 0 与字母 O），因此第一段"按钮测试"不会编译进去。

实际生效的路径只有一条：

```
main()
 └─ QApplication a(argc, argv)
 └─ LogManagerWidget w
      ├─ initUI()    : QVBoxLayout → 顶部 QHBoxLayout(标题 + 添加按钮)
      │                 → QScrollArea → m_contentWidget(QWidget) → m_logLayout(QVBoxLayout)
      └─ initStyle() : setStyleSheet(R"(...QSS...)")
 └─ w.setBackgroundImage(":/images/src/resources/images/sticky_note.png")
 └─ w.show()
 └─ return a.exec()
```

绘制与交互：

- `paintEvent`：背景图按 `KeepAspectRatioByExpanding` 缩放后居中裁剪铺满，无图时填 `#777777`；
- `mousePressEvent`：左键点击弹出"这里以后打开日志编辑窗口"提示（注释写的是双击，实现是单击，行为与注释不符）；
- `add_button`：弹出"这里用来新建日志"提示。

`TaskPage` 虽然完整，但**没有被任何窗口装载**，只能通过 `#define Q_TaskListWidget` 手动启用，说明"主界面 + 多页签"还没做。

---

## 6. 核心类职责

### Task（`src/models/Task.h`）

纯数据 + 访问器，无 Qt 元对象（无 Q_OBJECT、无 Q_PROPERTY），因此不能直接放进信号槽或 `QVariant`。字段：`m_title`、`m_description`、`m_completed`（默认 false）。

命名瑕疵：`setDescrption()` 拼写错误（少 `i`），而 `main.cpp` 里又调用了 `getDescriptiom()`（已被注释掉的死分支），实际编译器只会校验被编译的分支。

### TaskService（`src/services/TaskService.h`）

```
addTask(const Task&)                  // 追加
removeTask(int index) -> bool         // 越界返回 false
updateTask(int index, const Task&)    // 越界返回 false
getAllTasks() -> QList<Task>          // 值拷贝返回
getTaskCount() -> int
```

设计问题：
1. **以 int 索引作为主键**，UI 与数据强耦合（`TaskPage::deleteTask` 直接用 `currentRow()`），一旦排序/过滤，索引即失效；
2. **返回值不统一**：`addTask` 是 void，其余是 bool，没有使用 `common/Result.h`；
3. **值拷贝**：`getAllTasks()` 每次复制整个列表，UI 刷新代价随数据量线性增长；
4. 无信号通知，UI 必须手动 `refreshTaskList()`，MVVM/MVC 意义上的单向数据流不成立。

### LogManagerWidget（`src/ui/page/LogManagerWidget.*`）

当前唯一"长得像成品"的窗口：便签背景 + 滚动容器。结构上把布局、样式、绘制、交互全部塞在一个类里，属于典型的"胖 Widget"，后续应把样式外移到 `main.qss`、把便签条目抽成独立 `LogCard` 子控件。

### 空壳类的隐患

`MainWindow`、`HomePage`、`SchedulePage`、`TaskDialog`、`ScheduleDialog`、`Schedule`、`DatabaseManager`、两个 Repository、两个 Service/枚举头文件——都只是 `class X {};` 加 include guard。它们出现在 `CMakeLists.txt` 的源文件列表里，但**不参与真实逻辑**；其中 `Schedule` 等头文件甚至没有 include guard 之外的内容，属于纯目录占位。

---

## 7. 构建体系

`CMakeLists.txt` 是全项目唯一的构建描述，特点与问题：

| 项 | 现状 | 风险 |
| --- | --- | --- |
| `cmake_minimum_required(VERSION 4.0)` | CMake 4.x 才有的版本号 | 低版本 CMake 直接报错；若本机是 3.x 则无法配置 |
| `set(CMAKE_PREFIX_PATH "D:/Qt_install/6.5.3/mingw_64")` | 硬编码 | 换机器/换 Qt 版本必须改文件，无法用 `-DCMAKE_PREFIX_PATH=` 覆盖（会被本行覆盖） |
| 所有源码平铺进 `add_executable(project ...)` | 单 target | 无静态库拆分，UI/业务/数据耦合编译；增量编译需重编全部 |
| `tests/*.cpp` 直接编进主程序 | 测试目录没有独立 target | `tests/CmakeLists.txt` 拼写错误（应为 `CMakeLists.txt`），从未被 `add_subdirectory` 引入 |
| Windows 下的 DLL 拷贝 | `POST_BUILD` 复制 `Qt6Core/Gui/Widgets.dll` + `qwindows.dll` | 只处理 3 个 DLL，缺 `Qt6Sql`（一旦引入数据库）、缺 imageformats 插件、缺 `libgcc/libstdc++/libwinpthread` |
| `resource.qrc` | 相对路径 `src/resources/images/sticky_note.png` | 前缀是 `/images`，实际资源路径变成 `:/images/src/resources/images/...`，与直觉不符，建议 qrc 内用 alias |

构建产物目录：`build/`、`cmake-build-debug/`（IDE 生成，已被 `.gitignore` 之外的方式忽略，注意不要提交）。

---

## 8. 已识别的缺陷与技术债（按优先级）

**阻断级（会编译失败或行为错误）**

1. `src/models/Log.h`：`#include <QDataTime>` 不存在，应为 `<QDateTime>`；且 `Log` 同时有 `text` 与 `content` 两个语义重复字段。目前无人 include 该头文件所以"侥幸不报错"，一旦使用即炸。
2. `main.cpp` 第 12 行 `#define Q_0` 与第 16 行 `#ifdef Q_O` 宏名不一致，实验分支永久失效。
3. `main.cpp` 里 `#ifdef Q_1` 分支的 `return 0;` 会让后面的代码不可达；末尾还有多余的 `return QApplication::exec();` 永远不会执行。
4. `MainWindow` 未继承 `QWidget`，无法作为主窗口挂载任何页面。

**结构级**

5. Service 绕过 Repository 直接持有内存 `QList`，分层形同虚设；换数据库时需重写 Service。
6. `TaskRepossitory` 类名与文件名拼写错误，越早改成本越低（当前仅两处引用：`CMakeLists.txt`、自身实现）。
7. `Log` 与 `Task` 两个模型语义高度重叠（标题 + 内容 + 完成态 + 时间），缺少统一抽象。
8. 枚举头（`TaskStatus`/`TaskPriority`）空置，但 `Task` 已有 `m_completed` 布尔，说明状态机设计尚未定型。
9. 全项目没有信号槽跨层通信：数据变更靠 UI 手调 `refresh`，规模稍大即难以维护。

**工程级**

10. `docs/` 三个 md 与 `readme.md` 全空，知识无法沉淀。
11. 测试为空且未接入构建（`tests/CmakeLists.txt` 拼写错误）。
12. `main.qss` 空置，样式硬编码在 C++ 字符串里，无法热更新。
13. CMake 硬编码 Qt 路径、`cmake_minimum_required(4.0)`、单 target 编译。

---

## 9. 演进建议（按依赖顺序）

1. **修入口**：删掉 `main.cpp` 的 4 段 `#ifdef` 实验代码，把 `Application` 实现成真正的应用启动器（加载 qss、初始化数据库、创建 `MainWindow`）。
2. **立主窗口**：`MainWindow : public QMainWindow`，用 `QStackedWidget` + 侧边导航装载 `HomePage` / `TaskPage` / `SchedulePage` / `LogManagerWidget`。
3. **打通持久化**：`DatabaseManager` 单例封装 `QSqlDatabase`（建议 SQLite，路径放 `QStandardPaths::AppDataLocation`），实现建表；`TaskRepository` 落实 CRUD 并把 `TaskService` 改为持有 Repository 引用。
4. **主键改造**：`Task` 增加 `int id`，Repository 负责回填；Service 的 `removeTask(int index)` 改为 `removeTask(int id)`，消除"索引即主键"的隐式约定。
5. **统一返回**：把 `common/Result.h` 实现为 `Result<T>`（成功/错误码/消息），所有 Service 方法返回它。
6. **模型收敛**：实现 `TaskStatus`/`TaskPriority` 枚举（`enum class` + `Q_ENUM`），`Task` 用状态枚举替换 `bool completed`；`Log` 与 `Task` 二选一保留。
7. **构建拆分**：`src/` 编译为静态库 `personmgr_core`，`app/` 只留 main，`tests/` 建独立 `CMakeLists.txt` + `enable_testing()` + Qt Test。
8. **样式外移**：把 `LogManagerWidget` 内的 QSS 迁到 `main.qss`，`Application` 启动时统一 `setStyleSheet`。

---

## 10. 一句话总结

这是一个**骨架正确、血肉只有一条腿**的教学型 Qt 项目：目录分层（UI/Service/Repository/DB/Models/Common）符合教科书结构，但真正可运行的只有"便签背景的日志窗口 + 内存版任务列表"两块拼图；数据库、仓储、日程、主窗口、测试、文档均为空壳。下一步的瓶颈不在写业务，而在**把 `MainWindow + DatabaseManager + Repository` 这条主脊梁立起来**，否则每个新功能都会重复堆在 `QList` 和单个 Widget 里。

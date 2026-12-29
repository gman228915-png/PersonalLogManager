cmake_minimum_required(VERSION 3.21)
project(DailyRecord VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ---------------------------------------------------------------- Qt 路径
# 统一走 QT_ROOT：优先环境变量 QT_ROOT / QTDIR，其次用本机默认安装位置兜底。
# 换机器时只需设置环境变量或在配置阶段传 -DQT_ROOT=...
if (NOT DEFINED QT_ROOT)
    if (DEFINED ENV{QT_ROOT})
        set(QT_ROOT "$ENV{QT_ROOT}")
    elseif (DEFINED ENV{QTDIR})
        set(QT_ROOT "$ENV{QTDIR}")
    else ()
        set(QT_ROOT "D:/Qt_install/6.5.3/mingw_64")
    endif ()
endif ()
set(QT_ROOT "${QT_ROOT}" CACHE PATH "Qt6 安装目录（包含 bin/ 和 lib/）")
list(PREPEND CMAKE_PREFIX_PATH "${QT_ROOT}")

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Sql)

# ---------------------------------------------------------------- 核心库
# 模型 / 仓储 / 服务 / 数据库，不依赖界面，供主程序和单元测试共用
set(CORE_SOURCES
        src/models/Task.cpp
        src/models/Goal.cpp
        src/models/SubGoal.cpp
        src/repositories/TaskRepository.cpp
        src/services/TaskService.cpp
        src/services/GoalService.cpp
        src/database/DatabaseManager.cpp
)
set(CORE_HEADERS
        src/models/Task.h
        src/models/Goal.h
        src/models/SubGoal.h
        src/repositories/TaskRepository.h
        src/services/TaskService.h
        src/services/GoalService.h
        src/database/DatabaseManager.h
)

add_library(logcore STATIC ${CORE_SOURCES} ${CORE_HEADERS})
target_include_directories(logcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(logcore PUBLIC Qt6::Core Qt6::Sql)

# ---------------------------------------------------------------- 主程序
set(APP_SOURCES
        app/main.cpp
        src/ui/MainWindow.cpp
        src/ui/LogManageWindow.cpp
        src/ui/page/LogManagerWidget.cpp
        src/ui/page/TaskPage.cpp
        src/ui/page/LogManagePage.cpp
        src/ui/page/GoalPage.cpp
        src/ui/dialogs/TaskDialog.cpp
        src/ui/dialogs/GoalDialog.cpp
        src/ui/dialogs/SubGoalDialog.cpp
)
set(APP_HEADERS
        src/ui/MainWindow.h
        src/ui/LogManageWindow.h
        src/ui/page/LogManagerWidget.h
        src/ui/page/TaskPage.h
        src/ui/page/LogManagePage.h
        src/ui/page/GoalPage.h
        src/ui/dialogs/TaskDialog.h
        src/ui/dialogs/GoalDialog.h
        src/ui/dialogs/SubGoalDialog.h
)

add_executable(DailyRecord ${APP_SOURCES} ${APP_HEADERS} resource.qrc)
target_link_libraries(DailyRecord PRIVATE logcore Qt6::Gui Qt6::Widgets)

#生成的程序名为 Daily Record.exe，CMake 内部仍用 target 名 DailyRecord 引用
#WIN32_EXECUTABLE：按 GUI 子系统链接，运行时不再弹出 Windows 控制台黑框
set_target_properties(DailyRecord PROPERTIES
        OUTPUT_NAME "Daily Record"
        WIN32_EXECUTABLE TRUE)

# ---------------------------------------------------------------- 运行时依赖
# 优先用 windeployqt 一次性收齐 Qt DLL 与插件（platforms / sqldrivers 等）；
# 没有这个工具时退回手工拷贝，保证 SQLite 驱动不会漏。
if (WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_ROOT}/bin")
    if (WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET DailyRecord POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --no-translations
                --no-system-d3d-compiler
                --no-opengl-sw
                "$<TARGET_FILE:DailyRecord>"
                COMMENT "windeployqt：收集 Qt 运行时依赖")
    else ()
        foreach (QT_LIB Core Gui Widgets Sql)
            add_custom_command(TARGET DailyRecord POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy
                    "${QT_ROOT}/bin/Qt6${QT_LIB}.dll"
                    "$<TARGET_FILE_DIR:DailyRecord>")
        endforeach ()
        add_custom_command(TARGET DailyRecord POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:DailyRecord>/plugins/platforms/"
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_ROOT}/plugins/platforms/qwindows.dll"
                "$<TARGET_FILE_DIR:DailyRecord>/plugins/platforms/"
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:DailyRecord>/plugins/sqldrivers/"
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_ROOT}/plugins/sqldrivers/qsqlite.dll"
                "$<TARGET_FILE_DIR:DailyRecord>/plugins/sqldrivers/")
    endif ()
endif ()

# ---------------------------------------------------------------- 单元测试
option(BUILD_TESTS "构建单元测试" OFF)
if (BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()

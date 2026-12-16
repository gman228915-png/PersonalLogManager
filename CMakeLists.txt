cmake_minimum_required(VERSION 4.0)
project(project)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_PREFIX_PATH "D:/Qt_install/6.5.3/mingw_64")

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        REQUIRED)

add_executable(project app/main.cpp
        app/Application.cpp
        app/Application.h
        src/ui/MainWindow.cpp
        src/ui/MainWindow.h
        src/ui/page/HomePage.cpp
        src/ui/page/HomePage.h
        src/ui/page/TaskPage.cpp
        src/ui/page/TaskPage.h
        src/ui/page/SchedulePage.cpp
        src/ui/page/SchedulePage.h
        src/ui/dialogs/TaskDialog.cpp
        src/ui/dialogs/TaskDialog.h
        src/ui/dialogs/ScheduleDialog.cpp
        src/ui/dialogs/ScheduleDialog.h
        src/services/TaskService.cpp
        src/services/TaskService.h
        src/services/ScheduleService.cpp
        src/services/ScheduleService.h
        src/repositories/TaskRepossitory.cpp
        src/repositories/TaskRepossitory.h
        src/repositories/ScheduleRepository.cpp
        src/repositories/ScheduleRepository.h
        src/database/DatabaseManager.cpp
        src/database/DatabaseManager.h
        src/models/Task.h
        src/models/Schedule.h
        src/models/enums/TaskStatus.h
        src/models/enums/TaskPriority.h
        src/common/Result.h
        src/common/Constants.h
        src/common/DateUtils.h
        tests/TaskServiceTest.cpp
        tests/ScheduleServiceTest.cpp
        src/models/Task.cpp
        src/models/Log.h
        src/ui/page/LogManagerWidget.cpp
        src/ui/page/LogManagerWidget.h

        resource.qrc
)
target_link_libraries(project
        Qt::Core
        Qt::Gui
        Qt::Widgets
)
target_include_directories(
        project PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(DEBUG_SUFFIX)
    if (MSVC AND CMAKE_BUILD_TYPE MATCHES "Debug")
        set(DEBUG_SUFFIX "d")
    endif ()
    set(QT_INSTALL_PATH "${CMAKE_PREFIX_PATH}")
    if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
        set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
            set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        endif ()
    endif ()
    if (EXISTS "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
    endif ()
    foreach (QT_LIB Core Gui Widgets)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/bin/Qt6${QT_LIB}${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
    endforeach (QT_LIB)
endif ()

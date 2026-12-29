# 单元测试：统一链接核心库 logcore，不需要重复列出源文件
find_package(Qt6 6.2 REQUIRED COMPONENTS Test)

add_executable(task_service_test TaskServiceTest.cpp)
target_link_libraries(task_service_test PRIVATE logcore Qt6::Test)

# 测试程序是控制台程序，windeployqt 只服务主程序，这里显式补齐运行所需 DLL
if (WIN32)
    add_custom_command(TARGET task_service_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_ROOT}/bin/Qt6Core.dll"
            "${QT_ROOT}/bin/Qt6Sql.dll"
            "${QT_ROOT}/bin/Qt6Test.dll"
            "$<TARGET_FILE_DIR:task_service_test>")
endif ()

add_test(NAME task_service_test COMMAND task_service_test)

# SQLite 驱动插件在 Qt 安装目录里，测试进程需要知道去哪找
set_tests_properties(task_service_test PROPERTIES
        ENVIRONMENT "QT_PLUGIN_PATH=${QT_ROOT}/plugins")

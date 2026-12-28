# ============================================================
# MergeGrid 的 CMake 构建脚本
#
# 作用：
# 1. 查找 Qt 6 的 Core / Widgets 模块；
# 2. 把 main.cpp 与 GameWidget 的实现编译成可执行程序；
# 3. 保留 Qt 6 标准初始化，为后续信号与槽、界面及资源系统提供支持。
# ============================================================

# CMake 最低版本要求。
cmake_minimum_required(VERSION 3.19)

# 定义项目名称与启用的语言。
project(MergeGrid LANGUAGES CXX)

# 使用 C++17 标准。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 Qt 6，最低版本 6.5。
# REQUIRED：找不到 Qt 时直接报错停止。
# COMPONENTS Core Widgets：
# - Core：基础对象、事件循环、定时器等基础能力；
# - Widgets：窗口、控件、布局与事件处理。
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

# Qt 6 标准项目初始化：配置 AUTOMOC / AUTOUIC 等标准设置。
# 当前没有 Q_OBJECT 和 .ui，但保留该初始化不影响正常构建。
qt_standard_project_setup()

# 定义可执行目标，列出所有源文件。
# WIN32：Windows 下按 GUI 程序链接。
# MACOSX_BUNDLE：macOS 下生成 .app 包。
qt_add_executable(MergeGrid
    WIN32 MACOSX_BUNDLE
    main.cpp
    gamewidget.h
    gamewidget.cpp
)

# 链接 Qt 模块（PRIVATE 表示仅本目标使用）。
target_link_libraries(MergeGrid PRIVATE
    Qt::Core
    Qt::Widgets
)

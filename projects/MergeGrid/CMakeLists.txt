# ============================================================
# MergeGrid 的 CMake 构建脚本
#
# 作用：
# 1. 查找 Qt 6 的 Core / Widgets 模块；
# 2. 把棋盘逻辑和窗口编译成 MergeGrid 可执行程序；
# 3. 由 AUTOMOC 扫描 gamewidget.h 中的 Q_OBJECT 并生成 moc 代码。
# ============================================================

cmake_minimum_required(VERSION 3.19)
project(MergeGrid LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
qt_standard_project_setup()

# 注意：带 Q_OBJECT 的头文件也列进目标源文件列表。
qt_add_executable(MergeGrid
    WIN32 MACOSX_BUNDLE
    main.cpp
    gamewidget.h gamewidget.cpp
    mergeboard.h mergeboard.cpp
)

target_compile_features(MergeGrid PRIVATE cxx_std_17)

# PRIVATE：依赖只供 MergeGrid 自身使用，不向外传播。
target_link_libraries(MergeGrid PRIVATE Qt::Core Qt::Widgets)

# 直接把 QSS 和下拉箭头嵌入目标，运行时通过 :/style.qss 等路径访问。
qt_add_resources(MergeGrid "style" PREFIX "/" FILES style.qss chevron.xpm)

# 参考 10-LayeredTaskLab。顶层统一查找 Qt 模块并开启 AUTOMOC 等标准设置。
cmake_minimum_required(VERSION 3.19)
project(PhotoBatch LANGUAGES CXX)
include(CTest)

# Core：QObject/QThread/QString/事件循环等基础能力。
# Widgets：GUI 控件（只允许 ui 层链接，core 层不得链接）。
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Concurrent)
qt_standard_project_setup()

# core 先定义静态库与独立自测程序，ui 再定义 GUI 可执行程序。
add_subdirectory(core)
add_subdirectory(ui)

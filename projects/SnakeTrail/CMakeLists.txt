# ============================================================
# SnakeTrail 的 CMake 构建脚本
#
# 作用：
# 1. 查找 Qt 6 的 Core / Widgets 模块；
# 2. 把 main.cpp 编译成可执行程序 SnakeTrail；
# 3. 保留 Qt 6 标准项目初始化。
# ============================================================

cmake_minimum_required(VERSION 3.19)
project(SnakeTrail LANGUAGES CXX)

# 使用 C++17 标准。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 Qt 6 的 Core 和 Widgets 模块。
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

# 配置 AUTOMOC / AUTOUIC 等 Qt 标准设置。
qt_standard_project_setup()

# 定义可执行目标，列出所有源文件。
qt_add_executable(SnakeTrail
    WIN32 MACOSX_BUNDLE
    main.cpp
)

# 链接 Qt 模块（PRIVATE 表示仅本目标使用）。
target_link_libraries(SnakeTrail PRIVATE
    Qt::Core
    Qt::Widgets
)

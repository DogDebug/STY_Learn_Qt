# ============================================================
# WeatherBoard 的 CMake 构建脚本
#
# 作用：
# 1. 查找 Qt 6 的 Core / Gui / Widgets / Network 模块；
# 2. 把异步天气服务、Model/View 和窗口编译成可执行程序；
# 3. 由 AUTOMOC 扫描带 Q_OBJECT 的项目头文件并生成 moc 代码。
# ============================================================

cmake_minimum_required(VERSION 3.19)
project(WeatherBoard LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Network)
qt_standard_project_setup()

qt_add_executable(WeatherBoard
    WIN32 MACOSX_BUNDLE
    main.cpp
    weatherdata.h
    weatherdata.cpp
    weatherlistmodel.h
    weatherlistmodel.cpp
    weathercontroller.h
    weathercontroller.cpp
    weatherdelegate.h
    weatherdelegate.cpp
    weatherwindow.h
    weatherwindow.cpp
)

target_compile_features(WeatherBoard PRIVATE cxx_std_17)
target_link_libraries(WeatherBoard PRIVATE
    Qt::Core
    Qt::Gui
    Qt::Widgets
    Qt::Network
)

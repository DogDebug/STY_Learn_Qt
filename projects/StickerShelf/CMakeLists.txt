# ============================================================
# StickerShelf 的 CMake 构建脚本
# Widgets 提供 Model/View 与自绘控件，Network 发起异步请求，
# Concurrent 把目录扫描和图片解码放到工作线程。
# ============================================================
cmake_minimum_required(VERSION 3.19)
project(StickerShelf LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network Concurrent)
qt_standard_project_setup()

# WIN32：Windows 下按 GUI 程序链接（不弹控制台窗口）。
qt_add_executable(StickerShelf
    WIN32 MACOSX_BUNDLE
    main.cpp
    stickerwindow.h stickerwindow.cpp
    stickermodel.h stickermodel.cpp
    stickerdelegate.h stickerdelegate.cpp
)
target_compile_features(StickerShelf PRIVATE cxx_std_17)
target_link_libraries(StickerShelf PRIVATE Qt::Widgets Qt::Network Qt::Concurrent)

# 将样式和示例图编入程序，运行时通过 :/ 路径访问。
qt_add_resources(StickerShelf "stickers" PREFIX "/" FILES
    style.qss
    samples/1f63b.png samples/1f60e.png samples/1f979.png samples/1f389.png
    samples/1f634.png samples/1f640.png samples/1f602.png samples/1f44d.png
)

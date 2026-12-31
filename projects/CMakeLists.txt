cmake_minimum_required(VERSION 3.19)
project(QtWidgetsProjects LANGUAGES CXX)
include(CTest)

# 阶段一：Qt 核心机制与 Widgets。
add_subdirectory(MergeGrid)
add_subdirectory(LinkPairs)

# 阶段二：Model/View、文件与网络。
add_subdirectory(StickerShelf)
add_subdirectory(WeatherBoard)

# 阶段三：多线程与 CMake 工程化。
add_subdirectory(PhotoBatch)
add_subdirectory(FileScout)

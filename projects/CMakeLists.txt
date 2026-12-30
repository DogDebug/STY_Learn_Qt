cmake_minimum_required(VERSION 3.19)
project(QtWidgetsProjects LANGUAGES CXX)

# 阶段一：Qt 核心机制与 Widgets。
add_subdirectory(MergeGrid)
add_subdirectory(LinkPairs)

# 阶段二：Model/View、文件与网络。
add_subdirectory(StickerShelf)
add_subdirectory(WeatherBoard)

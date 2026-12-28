# STY_Learn_Qt

基于 Qt 6、C++17、Qt Widgets 和 CMake
的软件开发实习学习记录。

## Learning Roadmap

- [x] QT00：官方文档使用
- [x] QT01：Qt 知识图谱
- [ ] QT10：C++ 地基
- [ ] QT20：Qt 核心机制与 Widgets
- [ ] QT30：模型视图与数据网络 IO
- [ ] QT40：多线程与 CMake 工程化
- [ ] 综合实习项目

## Repository Structure

- Tutorials：实习参考教程
- TestFilesQt：教程配套代码
- notes：每日学习笔记
- labs：学习实验
- [projects](projects/)：Qt Widgets 实践项目

## 第二层实践 · Qt 核心机制与 Widgets

| 项目 | 玩法 | 对应知识点 |
| --- | --- | --- |
| [2048](projects/MergeGrid/) | 方向键或 WASD 移动，合并相同数字。支持 3 × 3、4 × 4、5 × 5 三种棋盘，按 P 暂停或继续，各棋盘的最高分会在重启后保留。 | 键盘事件、`QPainter`、自定义信号、对象树、`QSettings` |
| [连连看](projects/LinkPairs/) | 点选两张相同牌，最多拐两次，可从外圈绕行。支持三档难度、计步计时、通关弹窗，死局时自动重排剩余牌。 | 鼠标事件、`QPainter`、`QTimer`、自定义信号、对象树 |
| [城市天气看板](projects/WeatherBoard/) | 关注最多 8 座城市，搜索添加、筛选和移除；异步读取实况和当日预报，断网时保留带离线标记的缓存。 | `QAbstractListModel`、`QSortFilterProxyModel`、自定义 Delegate、`QNetworkAccessManager`、JSON、`QTimer` |

项目入口负责窗口布局、QSS 和信号槽连接，数据 Model 或棋盘规则放在独立类中，界面 Delegate 或 Widget 负责绘制和交互。第二层课程对应 [QT20 · Qt 核心机制与 Widgets 基础](Tutorials/20-第二层-Qt核心机制与Widgets基础.md)。

### 游戏截图

| 2048 | 连连看 |
| --- | --- |
| ![2048 的标准棋盘与分数面板](projects/MergeGrid/preview.png) | ![连连看配对成功时的外圈连线](projects/LinkPairs/preview.png) |

## 第三层实践 · 异步网络与 Model/View

| 项目 | 功能 | 对应知识点 |
| --- | --- | --- |
| [城市天气看板](projects/WeatherBoard/) | 搜索城市并关注，查看实时温度、体感、风速、湿度和当日高低温；筛选城市、手动刷新、定时刷新，支持本地 JSON 缓存和离线显示。 | 自定义 `QAbstractListModel`、Role、`QSortFilterProxyModel`、自绘 Delegate、`QNetworkReply` 生命周期、异步 JSON、`QSettings`、事件循环 |

数据使用 Open-Meteo 的城市搜索与天气预报接口，无需 API Key。网络暂时不可用时，界面保留最后一次成功获取的数据，并标记为离线缓存。Qt Creator 打开 [projects/WeatherBoard/CMakeLists.txt](projects/WeatherBoard/CMakeLists.txt) 可单独构建。项目对应 [QT30 · 模型视图与数据网络 IO](Tutorials/30-第三层-模型视图与数据网络IO.md)。

### 本地构建与运行

使用 Qt 6.5+、C++17 和 CMake 3.19+。天气看板另外需要 Qt Network 模块。在 Qt Creator 中打开 [projects/CMakeLists.txt](projects/CMakeLists.txt)，选用 Qt 6 Desktop Kit，再选择 `MergeGrid`、`LinkPairs` 或 `WeatherBoard` 运行。也可以直接打开各自目录下的 `CMakeLists.txt` 单独构建。

在已配置 Qt Kit 环境的终端中，可以从仓库根目录一次构建两个项目。

```powershell
cmake -S projects -B build -G Ninja
cmake --build build
```

Windows 下，Ninja 将程序分别生成到 `build/MergeGrid/MergeGrid.exe`、`build/LinkPairs/LinkPairs.exe` 和 `build/WeatherBoard/WeatherBoard.exe`。

## 学习记录索引

| 日期       | 学习笔记                       | 本次记录                                                              |
| ---------- | ------------------------------ | --------------------------------------------------------------------- |
| 2026-12-26 | [初识 Qt](notes/2026.12.26.md) | 梳理 Qt、Qt Widgets、Qt Creator 和 C++ 的关系，记录如何查阅 Qt 文档。 |
| 2026-12-27 |                                | 第二层实践，完成 2048 和连连看。 |
| 2026-12-28 |                                | 第三层实践，完成城市天气看板。 |

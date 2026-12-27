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

每个项目的 `main.cpp` 负责窗口布局、QSS 和信号槽连接，`*widget.cpp` 负责输入与绘制，`*board.cpp` 负责棋盘规则。课程对应 [QT20 · Qt 核心机制与 Widgets 基础](Tutorials/20-第二层-Qt核心机制与Widgets基础.md)。

### 游戏截图

| 2048 | 连连看 |
| --- | --- |
| ![2048 的标准棋盘与分数面板](projects/MergeGrid/preview.png) | ![连连看配对成功时的外圈连线](projects/LinkPairs/preview.png) |

### 本地构建与运行

使用 Qt 6.5+（Core、Widgets）、C++17 和 CMake 3.19+。在 Qt Creator 中打开 [projects/CMakeLists.txt](projects/CMakeLists.txt)，选用 Qt 6 Desktop Kit，再选择 `MergeGrid` 或 `LinkPairs` 运行。也可以直接打开各自目录下的 `CMakeLists.txt` 单独构建。

在已配置 Qt Kit 环境的终端中，可以从仓库根目录一次构建两个项目。

```powershell
cmake -S projects -B build -G Ninja
cmake --build build
```

Windows 下，Ninja 将程序分别生成到 `build/MergeGrid/MergeGrid.exe` 和 `build/LinkPairs/LinkPairs.exe`。

## 学习记录索引

| 日期       | 学习笔记                       | 本次记录                                                              |
| ---------- | ------------------------------ | --------------------------------------------------------------------- |
| 2026-12-26 | [初识 Qt](notes/2026.12.26.md) | 梳理 Qt、Qt Widgets、Qt Creator 和 C++ 的关系，记录如何查阅 Qt 文档。 |
| 2026-12-27 |                                | 第二层实践，完成 2048 和连连看。 |

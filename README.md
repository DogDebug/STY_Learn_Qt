# STY_Learn_Qt

Qt 6 软件开发实习记录。四个桌面项目使用 C++17、Qt Widgets 和 CMake，可独立构建。

[阶段一](#阶段一) · [阶段二](#阶段二) · [学习记录索引](#学习记录索引) · [本地构建与运行](#本地构建与运行)

## 阶段一

**Qt 核心机制与 Widgets** · [2026-12-27 提交 · 2048 和连连看](https://github.com/DogDebug/STY_Learn_Qt/commit/091c5f1c786900928eeb50eef8fa4adb15f11243)

| [2048 · MergeGrid](projects/MergeGrid/) | [连连看 · LinkPairs](projects/LinkPairs/) |
| --- | --- |
| ![2048 的标准棋盘与分数面板](projects/MergeGrid/preview.png) | ![连连看配对成功时的外圈连线](projects/LinkPairs/preview.png) |
| 用方向键或 WASD 移动，按 P 暂停或继续。可选 3 × 3、4 × 4、5 × 5 棋盘，分别保存最高分。 | 点选两张相同的牌，连线最多转两次弯，可从外圈绕行。支持三档难度、计时和计步，遇到死局自动重排。 |
| **练习** · 键盘事件、`QPainter` 绘图、自定义信号、`QSettings` | **练习** · 鼠标事件、`QPainter` 绘图、`QTimer`、对象树 |

两款游戏都把棋盘规则和界面绘制分开。可以从 [数字合并规则](projects/MergeGrid/mergeboard.cpp) 和 [配对路径判断](projects/LinkPairs/linkboard.cpp) 开始读。

## 阶段二

**Model/View + 文件 + 网络**

| [主推 1 · 表情包收藏馆](projects/StickerShelf/) | [主推 2 · 城市天气看板](projects/WeatherBoard/) |
| --- | --- |
| ![表情包收藏馆的缩略图、标签和星级评分](projects/StickerShelf/preview.png) | ![城市天气看板的北京、上海、广州实况卡片](projects/WeatherBoard/preview.png) |
| 拖入图片或文件夹，双击预览，点星星评分。可编辑名称和标签，按文字和最低星级筛选，也可在线获取随机表情。 | 搜索并关注最多 8 座城市，查看实况和当日预报。支持筛选、手动刷新和每 15 分钟自动更新，断网时显示上次缓存。 |
| **练习** · [列表模型与筛选](projects/StickerShelf/stickermodel.cpp)、[星级绘制与回写](projects/StickerShelf/stickerdelegate.cpp)、后台加载缩略图、JSON 读写 | **练习** · [异步网络请求](projects/WeatherBoard/weathercontroller.cpp)、[自绘天气卡片](projects/WeatherBoard/weatherdelegate.cpp)、定时刷新、JSON 缓存 |
| [2026-12-30 提交 · StickerShelf](https://github.com/DogDebug/STY_Learn_Qt/commit/01c4a742d8b32cc548dc0b2dc5a3c0e80f9d2542) | [2026-12-28 提交 · WeatherBoard](https://github.com/DogDebug/STY_Learn_Qt/commit/fe989ef10179427e53077ef4a4407f7ed576e8f7) |

**收藏清单**　首次启动会载入 8 张示例图。收藏记录自动保存，也可从「清单」菜单导入或导出 JSON。清单只保存图片路径、名称、标签、评分和收藏时间。移除收藏会保留原图，换电脑时需另行复制图片并确保路径可用。

**素材与数据**　示例和随机表情来自 [Twemoji v14.0.2](projects/StickerShelf/samples/README.md)，由 Twitter, Inc. 及其他贡献者按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 授权。城市搜索和天气预报由 [Open-Meteo](https://open-meteo.com/) 提供。

## 学习记录索引

| 日期 | 学习笔记 | 本次记录 |
| --- | --- | --- |
| 2026-12-26 | [初识 Qt](notes/2026.12.26.md) | 梳理 Qt、Qt Widgets、Qt Creator 和 C++ 的关系，记录如何查阅 Qt 文档。 |
| 2026-12-27 | — | 阶段一 · 完成 2048 和连连看。 |
| 2026-12-28 | — | 阶段二 · 完成城市天气看板。 |
| 2026-12-30 | — | 阶段二 · 完成表情包收藏馆，练习模型筛选、星级回写和文件读写。 |

[全部 Markdown 笔记](notes/) · [实习教程](Tutorials/) · [配套实验](TestFilesQt/) · [项目选题](Project%20Theme/) · [实践源码](projects/)

## 本地构建与运行

使用 Qt 6.5+、C++17 和 CMake 3.19+。四个项目都需要 Qt Widgets，阶段二还需要 Qt Network，表情包收藏馆另用 Qt Concurrent。

在 Qt Creator 中打开 [projects/CMakeLists.txt](projects/CMakeLists.txt)，选择 Qt 6 Desktop Kit，再选择 `MergeGrid`、`LinkPairs`、`StickerShelf` 或 `WeatherBoard` 运行。单独构建时，打开对应项目目录里的 `CMakeLists.txt` 即可。

在已配置 Qt 和 Ninja 的终端中，从仓库根目录构建全部项目。以下最后一行在 Windows 上启动表情包收藏馆。

```powershell
cmake -S projects -B build -G Ninja
cmake --build build
.\build\StickerShelf\StickerShelf.exe
```

# 界面层通过 PRIVATE 链接核心库与 Widgets，依赖不向外传递。
qt_add_executable(FileScout WIN32 MACOSX_BUNDLE
    main.cpp mainwindow.h mainwindow.cpp
    resultmodel.h resultmodel.cpp
)
target_link_libraries(FileScout PRIVATE FileScout_core Qt::Widgets Qt::Concurrent)
qt_add_resources(FileScout "styles" PREFIX "/" FILES style.qss)

# 与前两阶段保持相同的可执行文件位置。
set_target_properties(FileScout PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")

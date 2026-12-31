# 带 Q_OBJECT 的头文件列进源文件列表，交给 AUTOMOC 扫描。
qt_add_library(PhotoBatch_core STATIC batchworker.h batchworker.cpp)
target_compile_features(PhotoBatch_core PUBLIC cxx_std_17)

# 核心库只链接 Qt::Core。
# PUBLIC：自身接口使用 Qt::Core，且下游目标也可传递获得 Core 依赖。
target_link_libraries(PhotoBatch_core PUBLIC Qt::Core)
target_include_directories(PhotoBatch_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(BUILD_TESTING)
    # 不写 WIN32 / MACOSX_BUNDLE，作为控制台程序运行，方便看 qDebug 输出。
    qt_add_executable(PhotoBatch_core_selftest core_selftest.cpp)
    target_link_libraries(PhotoBatch_core_selftest PRIVATE PhotoBatch_core)
    add_test(NAME PhotoBatch_core COMMAND PhotoBatch_core_selftest)
    set_tests_properties(PhotoBatch_core PROPERTIES TIMEOUT 15)
endif()

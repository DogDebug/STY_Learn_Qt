cmake_minimum_required(VERSION 3.19)
project(QtLearningWorkspace LANGUAGES CXX)

# Aggregate the independent projects for VS Code's compilation database.
add_subdirectory(../projects projects)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../projects/SnakeTrail/CMakeLists.txt")
    add_subdirectory(../projects/SnakeTrail projects/SnakeTrail)
endif()

file(GLOB lab_scripts LIST_DIRECTORIES false CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../TestFilesQt/*/CMakeLists.txt")
foreach(lab_script IN LISTS lab_scripts)
    get_filename_component(lab_dir "${lab_script}" DIRECTORY)
    get_filename_component(lab_name "${lab_dir}" NAME)
    add_subdirectory("${lab_dir}" "TestFilesQt/${lab_name}")
endforeach()

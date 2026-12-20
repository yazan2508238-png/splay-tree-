cmake_minimum_required(VERSION 3.16)
project(SplayTreeGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Works with Qt 6 or Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Tree.h is your splay tree (Tree.h and Tree.cpp merged). Do not add Tree.cpp here.
add_executable(SplayTreeGUI main.cpp TreeView.h Tree.h)
target_link_libraries(SplayTreeGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

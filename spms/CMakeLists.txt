cmake_minimum_required(VERSION 3.16)
project(spms CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
  set(QT_WIDGETS_TARGET Qt::Widgets)
else()
  find_package(Qt5 REQUIRED COMPONENTS Widgets)
  set(QT_WIDGETS_TARGET Qt5::Widgets)
endif()

add_library(spms_core STATIC
  core/src/commit.cc
  core/src/task.cc
  core/src/student.cc
  core/src/project.cc
  core/src/team.cc
  core/src/system.cc
)
target_include_directories(spms_core PUBLIC core/include)
set_target_properties(spms_core PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

add_executable(spms
  ui/main.cc
  ui/main_window.h
  ui/main_window.cc
)
target_link_libraries(spms PRIVATE spms_core ${QT_WIDGETS_TARGET})
set_target_properties(spms PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

if(MSVC)
  target_compile_options(spms_core PRIVATE /W4)
  target_compile_options(spms PRIVATE /W4)
else()
  target_compile_options(spms_core PRIVATE -Wall -Wextra)
  target_compile_options(spms PRIVATE -Wall -Wextra)
endif()

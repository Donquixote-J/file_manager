cmake_minimum_required(VERSION 3.20)
project(file_manager)

set(CMAKE_CXX_STANDARD 20)

find_package(wxWidgets REQUIRED COMPONENTS core base)
include(${wxWidgets_USE_FILE})

include_directories(${wxWidgets_INCLUDE_DIRS})

add_executable(file_manager FileManager.cpp)

target_link_libraries(file_manager ${wxWidgets_LIBRARIES})


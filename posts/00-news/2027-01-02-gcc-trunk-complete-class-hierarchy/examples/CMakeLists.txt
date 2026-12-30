cmake_minimum_required(VERSION 3.20)
project(complete_class_hierarchy CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(library SHARED library.cpp)

add_executable(checked main.cpp)
target_compile_options(checked PRIVATE -O2 -fwhole-program)
target_link_libraries(checked PRIVATE library)

add_executable(assumed main.cpp)
target_compile_options(assumed PRIVATE -O2 -fwhole-program -fcomplete-class-hierarchy)
target_link_libraries(assumed PRIVATE library)

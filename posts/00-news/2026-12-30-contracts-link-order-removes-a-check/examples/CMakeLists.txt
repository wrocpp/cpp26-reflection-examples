cmake_minimum_required(VERSION 3.25)
project(contracts_link_order CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(strict OBJECT strict.cpp)
target_compile_options(strict PRIVATE -fcontracts -fcontract-evaluation-semantic=enforce)

add_library(lax OBJECT main.cpp)
target_compile_options(lax PRIVATE -fcontracts -fcontract-evaluation-semantic=ignore)

# The same two object files, linked in two orders.
add_executable(enforce_first $<TARGET_OBJECTS:strict> $<TARGET_OBJECTS:lax>)
add_executable(ignore_first $<TARGET_OBJECTS:lax> $<TARGET_OBJECTS:strict>)

foreach(program enforce_first ignore_first)
    set_target_properties(${program} PROPERTIES LINKER_LANGUAGE CXX)
    # GCC 16 keeps the default contract-violation handler in stdc++exp.
    target_link_libraries(${program} PRIVATE stdc++exp)
endforeach()

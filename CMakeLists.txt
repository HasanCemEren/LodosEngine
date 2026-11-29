cmake_minimum_required(VERSION 3.20)
project(lodos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(lodos src/main.cpp)

find_package(glfw3 REQUIRED)
target_link_libraries(lodos PRIVATE glfw)
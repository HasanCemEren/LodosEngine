cmake_minimum_required(VERSION 3.20)
project(lodos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE lodossources CONFIGURE_DEPENDS src/*.cpp)
add_executable(lodos ${lodossources})
target_include_directories(lodos PRIVATE src)

find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG)

include(FetchContent)
FetchContent_Declare(
    vkbootstrap
    GIT_REPOSITORY https://github.com/charles-lunarg/vk-bootstrap
    GIT_TAG v1.4.363
)
FetchContent_MakeAvailable(vkbootstrap)

target_link_libraries(lodos PRIVATE SDL3::SDL3 Vulkan::Vulkan vk-bootstrap::vk-bootstrap)
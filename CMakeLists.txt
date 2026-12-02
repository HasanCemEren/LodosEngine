cmake_minimum_required(VERSION 3.20)
project(lodos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Dependencies
find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG)

include(FetchContent)
FetchContent_Declare(
    vkbootstrap
    GIT_REPOSITORY https://github.com/charles-lunarg/vk-bootstrap
    GIT_TAG v1.4.363
)
FetchContent_MakeAvailable(vkbootstrap)

# Engine target
file(GLOB_RECURSE lodossources CONFIGURE_DEPENDS src/*.cpp)
add_executable(lodos ${lodossources})
target_include_directories(lodos PRIVATE src)
target_compile_options(lodos PRIVATE -Wall -Wextra)
target_link_libraries(lodos PRIVATE SDL3::SDL3 Vulkan::Vulkan vk-bootstrap::vk-bootstrap)
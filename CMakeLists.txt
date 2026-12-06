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

# Shaders
find_program(GLSLC glslc REQUIRED)
set(shaderoutputdirectory ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${shaderoutputdirectory})
file(GLOB shadersources CONFIGURE_DEPENDS shaders/*.vert shaders/*.frag)

foreach(shadersource ${shadersources})
    get_filename_component(shadername ${shadersource} NAME)
    set(shaderoutput ${shaderoutputdirectory}/${shadername}.spv)
    add_custom_command(
        OUTPUT ${shaderoutput}
        COMMAND ${GLSLC} ${shadersource} -o ${shaderoutput}
        DEPENDS ${shadersource}
        COMMENT "Compiling shader ${shadername}"
        VERBATIM
    )
    list(APPEND shaderoutputs ${shaderoutput})
endforeach()

add_custom_target(shaders DEPENDS ${shaderoutputs})
add_dependencies(lodos shaders)
target_compile_definitions(lodos PRIVATE SHADERDIRECTORY="${shaderoutputdirectory}")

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

# Engine target (static library)
file(GLOB_RECURSE enginesources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_library(lodosengine STATIC ${enginesources})
target_include_directories(lodosengine PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_options(lodosengine PRIVATE -Wall -Wextra)
target_link_libraries(lodosengine PUBLIC SDL3::SDL3 Vulkan::Vulkan vk-bootstrap::vk-bootstrap)
target_compile_definitions(lodosengine PRIVATE SHADERDIRECTORY="${CMAKE_BINARY_DIR}/shaders")

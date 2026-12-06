add_executable(lodos-triangle main.cpp)
target_compile_options(lodos-triangle PRIVATE -Wall -Wextra)
target_link_libraries(lodos-triangle PRIVATE lodosengine)
lodosCompileShaders(lodos-triangle ${CMAKE_CURRENT_SOURCE_DIR}/shaders)

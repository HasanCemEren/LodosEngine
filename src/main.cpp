#include <iostream>
#include <cstdlib>
#include <GLFW/glfw3.h>

int main() {
    if(!glfwInit()) {
        std::cerr << "GLFW can't be initialized." << std::endl;
        return EXIT_FAILURE;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = glfwCreateWindow(640, 480, "My Title", nullptr, nullptr);
    if(window == nullptr) {
        std::cerr << "Window can't be initialized." << std::endl;
        glfwTerminate();
        return EXIT_FAILURE;
    }
    std::cout << "Window Created." << std::endl;

    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
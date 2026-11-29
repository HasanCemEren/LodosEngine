#include <iostream>
#include <cstdlib>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include "VkBootstrap.h"

int main() {
//SDL WINDOW
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL can't be initialized: " << SDL_GetError() << std::endl;
        return EXIT_FAILURE;
    }
    SDL_Window* window = SDL_CreateWindow("Lodos", 800, 600, SDL_WINDOW_VULKAN);
    if(window == nullptr) {
        std::cerr << "Window can't be created: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return EXIT_FAILURE;
    }

    std::cout << "Window Created: " << SDL_GetCurrentVideoDriver() << std::endl;

//INSTANCE CREATION
    vkb::InstanceBuilder instancebuilder;
    auto instanceresult = instancebuilder
        .set_app_name("Lodos")
        .require_api_version(1, 4, 0)
        .request_validation_layers(true)
        .use_default_debug_messenger()
        .build();
    if(!instanceresult) {
        std::cerr << "Failed to create Vulkan instance: " << instanceresult.error().message() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }
    vkb::Instance bootstrapinstance = instanceresult.value();
    VkInstance vulkaninstance = bootstrapinstance.instance;
    std::cout << "Vulkan instance created." << std::endl;

//SURFACE CREATION
    VkSurfaceKHR windowsurface = VK_NULL_HANDLE;
    if(!SDL_Vulkan_CreateSurface(window, vulkaninstance, nullptr, &windowsurface)) {
        std::cerr << "Failed to create surface: " << SDL_GetError() << std::endl;
        vkb::destroy_instance(bootstrapinstance);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }
    std::cout << "Surface created." << std::endl;
    
//MAIN LOOP
    bool running = true;
    while(running) {
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type == SDL_EVENT_QUIT) {
                running = false;
            }

        }
    }

//CLEAN-UP
    SDL_Vulkan_DestroySurface(vulkaninstance, windowsurface, nullptr);
    //instance
    vkb::destroy_instance(bootstrapinstance);
    //SDL_window
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
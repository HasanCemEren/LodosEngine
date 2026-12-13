#include <iostream>
#include "engine/platform/lodosWindow.h"

bool LodosWindow::init(const char* title, uint32_t width, uint32_t height) {
    //SDL WINDOW
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL can't be initialized: " << SDL_GetError() << std::endl;
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([]() { SDL_Quit(); });
    window = SDL_CreateWindow(title, width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if(window == nullptr) {
        std::cerr << "Window can't be created: " << SDL_GetError() << std::endl;
        deletionqueue.flush();
        return false;
    }
    std::cout << "Window Created: " << SDL_GetCurrentVideoDriver() << std::endl;
    deletionqueue.push([this]() { SDL_DestroyWindow(window); });
    return true;
}

void LodosWindow::cleanup() {
    deletionqueue.flush();
}

void LodosWindow::pollEvents() {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        if(event.type == SDL_EVENT_QUIT) {
            closerequested = true;
        }
    }
}

bool LodosWindow::isCloseRequested() const {
    return closerequested;
}

SDL_Window* LodosWindow::getHandle() const {
    return window;
}

bool LodosWindow::getPixelSize(int& width, int& height) const {
    return SDL_GetWindowSizeInPixels(getHandle(), &width, &height);
}
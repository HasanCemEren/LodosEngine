#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include "engine/core/lodosDeletionQueue.h"

class LodosWindow {
public:
    bool init(const char* title, uint32_t width, uint32_t height);
    void cleanup();
    void pollEvents();
    bool isCloseRequested() const;
    SDL_Window* getHandle() const;
    bool getPixelSize(int& width, int& height) const;

private:
    DeletionQueue deletionqueue;
    SDL_Window* window = nullptr;
    bool closerequested = false;
};

#pragma once
#include <cstdint>
#include <iostream>
#include "engine/core/lodosDeletionQueue.h"
#include "engine/platform/lodosWindow.h"
#include "engine/render/lodosContext.h"
#include "engine/render/lodosSwapchain.h"
#include "engine/render/lodosRenderer.h"

class LodosEngine {
public:
    bool init();
    bool run();
    void cleanup();

private:
    static constexpr uint32_t SCREEN_WIDTH = 800;
    static constexpr uint32_t SCREEN_HEIGHT = 600;

    bool recreateSwapchain(uint32_t width, uint32_t height);

    DeletionQueue deletionqueue;
    LodosWindow window;
    LodosContext context;
    LodosSwapchain swapchain;
    LodosRenderer renderer;
};

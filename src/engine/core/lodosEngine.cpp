#include "engine/core/lodosEngine.h"

bool LodosEngine::init() {
    if(!window.init("Lodos", SCREEN_WIDTH, SCREEN_HEIGHT)) {
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { window.cleanup(); });
    int windowwidth = 0;
    int windowheight = 0;
    if(!window.getPixelSize(windowwidth, windowheight)) {
        std::cerr << "Pixel size error: " << SDL_GetError()  << std::endl;
        deletionqueue.flush();
        return false;
    }
    if(!context.init(window)) {
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { context.cleanup(); });
    if(!swapchain.init(context, static_cast<uint32_t>(windowwidth), static_cast<uint32_t>(windowheight))) {
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { swapchain.cleanup(); });
    if(!renderer.init(context, swapchain)) {
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { renderer.cleanup(); });
    return true;
}

bool LodosEngine::run() {
    while(!window.isCloseRequested()) {
        window.pollEvents();
        if(!renderer.drawFrame(context, swapchain)) {
            return false;
        }
    }
    return true;
}

void LodosEngine::cleanup() {
    vkDeviceWaitIdle(context.getDevice());
    deletionqueue.flush();
}

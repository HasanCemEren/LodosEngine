#include "engine/core/lodosEngine.h"

bool LodosEngine::init() {
    if(!window.init("Lodos", SCREEN_WIDTH, SCREEN_HEIGHT)) {
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { window.cleanup(); });
    if(!context.init(window)) {
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { context.cleanup(); });
    if(!swapchain.init(context, SCREEN_WIDTH, SCREEN_HEIGHT)) {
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

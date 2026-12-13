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
        int width = 0;
        int height = 0;
        if(!window.getPixelSize(width, height)) return false;
        if(width == 0 || height == 0) {
            SDL_Delay(10);
            continue;
        }
        VkExtent2D swapchainextent = swapchain.getExtent();
        if(swapchainextent.width != static_cast<uint32_t>(width) || swapchainextent.height != static_cast<uint32_t>(height)) {
            if(!recreateSwapchain(static_cast<uint32_t>(width), static_cast<uint32_t>(height))) return false;
        }
        FrameResult drawframeresult = renderer.drawFrame(context, swapchain);
        if(drawframeresult == FrameResult::FAILED) {
            return false;
        } else if(drawframeresult == FrameResult::OUT_OF_DATE) {
            if(!recreateSwapchain(static_cast<uint32_t>(width), static_cast<uint32_t>(height))) return false;
        }
    }
    return true;
}

void LodosEngine::cleanup() {
    vkDeviceWaitIdle(context.getDevice());
    deletionqueue.flush();
}

bool LodosEngine::recreateSwapchain(uint32_t width, uint32_t height) {
    if(vkDeviceWaitIdle(context.getDevice()) != VK_SUCCESS)  return false;
    swapchain.cleanup();
    if(!swapchain.init(context, width, height)) return false;
    return true;
}

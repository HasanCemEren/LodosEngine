#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "VkBootstrap.h"
#include <cstdint>
#include "engine/lodosDeletionQueue.h"

class LodosEngine {
public:
    bool init();
    bool run();
    void cleanup();

private:
    static const uint32_t SCREEN_WIDTH = 800;
    static const uint32_t SCREEN_HEIGHT = 600;

    DeletionQueue deletionqueue;
    SDL_Window* window = nullptr;
    vkb::Instance bootstrapinstance;
    VkInstance vulkaninstance = VK_NULL_HANDLE;
    VkSurfaceKHR windowsurface = VK_NULL_HANDLE;
    vkb::Device bootstraplogicaldevice;
    VkDevice vulkandevice = VK_NULL_HANDLE;
    VkQueue vulkangraphicsqueue = VK_NULL_HANDLE;
    uint32_t graphicsqueuefamilyindex = 0;
    vkb::Swapchain bootstrapswapchain;
    VkSwapchainKHR vulkanswapchain = VK_NULL_HANDLE;
    std::vector<VkImage> swapchainimages;
    std::vector<VkImageView> swapchainimageviews;
    VkCommandPool vulkancommandpool = VK_NULL_HANDLE;
    VkCommandBuffer vulkancommandbuffer = VK_NULL_HANDLE;
    VkFence vulkanfence = VK_NULL_HANDLE;
    std::vector<VkSemaphore> renderfinishedsemaphores;
    VkSemaphore imageavailablesemaphore = VK_NULL_HANDLE;
};
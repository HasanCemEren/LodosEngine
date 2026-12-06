#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <cstdint>
#include <array>
#include "VkBootstrap.h"
#include "engine/core/lodosDeletionQueue.h"

struct FrameData {
    VkCommandBuffer commandbuffer = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkSemaphore imageavailablesemaphore = VK_NULL_HANDLE;
};

class LodosEngine {
public:
    bool init();
    bool run();
    void cleanup();

private:
    static constexpr uint32_t SCREEN_WIDTH = 800;
    static constexpr uint32_t SCREEN_HEIGHT = 600;
    static constexpr uint32_t FRAMES_IN_FLIGHT = 2;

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
    std::vector<VkSemaphore> renderfinishedsemaphores;
    std::array<FrameData, FRAMES_IN_FLIGHT> frames;
    uint32_t framenumber = 0;
    VkShaderModule vertexshadermodule = VK_NULL_HANDLE;
    VkShaderModule fragmentshadermodule = VK_NULL_HANDLE;
    VkPipelineLayout pipelinelayout = VK_NULL_HANDLE;
    VkPipeline graphicspipeline = VK_NULL_HANDLE;
};
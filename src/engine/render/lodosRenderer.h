#pragma once
#include <array>
#include <cstdint>
#include <vulkan/vulkan.h>
#include "engine/core/lodosDeletionQueue.h"
#include "engine/render/lodosContext.h"
#include "engine/render/lodosSwapchain.h"

enum class FrameResult { SUCCESS, OUT_OF_DATE, FAILED };

struct FrameData {
    VkCommandBuffer commandbuffer = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkSemaphore imageavailablesemaphore = VK_NULL_HANDLE;
};

class LodosRenderer {
public:
    bool init(const LodosContext& context, const LodosSwapchain& swapchain);
    FrameResult drawFrame(const LodosContext& context, const LodosSwapchain& swapchain);
    void cleanup();

private:
    static constexpr uint32_t FRAMES_IN_FLIGHT = 2;

    DeletionQueue deletionqueue;
    VkDevice vulkandevice = VK_NULL_HANDLE;
    VkCommandPool vulkancommandpool = VK_NULL_HANDLE;
    std::array<FrameData, FRAMES_IN_FLIGHT> frames;
    uint32_t framenumber = 0;
    VkShaderModule vertexshadermodule = VK_NULL_HANDLE;
    VkShaderModule fragmentshadermodule = VK_NULL_HANDLE;
    VkPipelineLayout pipelinelayout = VK_NULL_HANDLE;
    VkPipeline graphicspipeline = VK_NULL_HANDLE;
};

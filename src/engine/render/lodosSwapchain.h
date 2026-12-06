#pragma once
#include <vector>
#include <cstdint>
#include "VkBootstrap.h"
#include "engine/core/lodosDeletionQueue.h"
#include "engine/render/lodosContext.h"

class LodosSwapchain {
public:
    bool init(const LodosContext& context, uint32_t width, uint32_t height);
    void cleanup();
    VkSwapchainKHR getSwapchain() const;
    VkFormat getImageFormat() const;
    VkExtent2D getExtent() const;
    VkImage getImage(uint32_t imageindex) const;
    VkImageView getImageView(uint32_t imageindex) const;
    VkSemaphore getRenderFinishedSemaphore(uint32_t imageindex) const;

private:
    DeletionQueue deletionqueue;
    VkDevice vulkandevice = VK_NULL_HANDLE;
    vkb::Swapchain bootstrapswapchain;
    VkSwapchainKHR vulkanswapchain = VK_NULL_HANDLE;
    std::vector<VkImage> swapchainimages;
    std::vector<VkImageView> swapchainimageviews;
    std::vector<VkSemaphore> renderfinishedsemaphores;
};

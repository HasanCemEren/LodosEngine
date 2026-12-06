#pragma once
#include <cstdint>
#include "VkBootstrap.h"
#include "engine/core/lodosDeletionQueue.h"
#include "engine/platform/lodosWindow.h"

class LodosContext {
public:
    bool init(const LodosWindow& window);
    void cleanup();
    VkDevice getDevice() const;
    const vkb::Device& getBootstrapDevice() const;
    VkQueue getGraphicsQueue() const;
    uint32_t getGraphicsQueueFamilyIndex() const;

private:
    DeletionQueue deletionqueue;
    vkb::Instance bootstrapinstance;
    VkInstance vulkaninstance = VK_NULL_HANDLE;
    VkSurfaceKHR windowsurface = VK_NULL_HANDLE;
    vkb::Device bootstraplogicaldevice;
    VkDevice vulkandevice = VK_NULL_HANDLE;
    VkQueue vulkangraphicsqueue = VK_NULL_HANDLE;
    uint32_t graphicsqueuefamilyindex = 0;
};

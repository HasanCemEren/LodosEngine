#include <iostream>
#include <SDL3/SDL_vulkan.h>
#include "engine/render/lodosContext.h"

bool LodosContext::init(const LodosWindow& window) {
    //INSTANCE CREATION
    vkb::InstanceBuilder instancebuilder;
    auto instanceresult = instancebuilder
        .set_app_name("Lodos")
        .set_engine_name("Lodos")
        .require_api_version(1, 4, 0)
        .request_validation_layers(true)
        .use_default_debug_messenger()
        .build();
    if(!instanceresult) {
        std::cerr << "Failed to create Vulkan instance: " << instanceresult.error().message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    bootstrapinstance = instanceresult.value();
    vulkaninstance = bootstrapinstance.instance;
    std::cout << "Vulkan instance created." << std::endl;
    deletionqueue.push([this]() { vkb::destroy_instance(bootstrapinstance); });

    //SURFACE CREATION
    if(!SDL_Vulkan_CreateSurface(window.getHandle(), vulkaninstance, nullptr, &windowsurface)) {
        std::cerr << "Failed to create surface: " << SDL_GetError() << std::endl;
        deletionqueue.flush();
        return false;
    }
    std::cout << "Surface created." << std::endl;
    deletionqueue.push([this]() { SDL_Vulkan_DestroySurface(vulkaninstance, windowsurface, nullptr); });

    //PHYSICAL DEVICE FEATURE SELECTION
    VkPhysicalDeviceVulkan12Features features12{};
        features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        features12.bufferDeviceAddress = VK_TRUE;
        features12.descriptorIndexing = VK_TRUE;
    VkPhysicalDeviceVulkan13Features features13{};
        features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        features13.dynamicRendering = VK_TRUE;
        features13.synchronization2 = VK_TRUE;

    //PHYSICAL DEVICE SELECTION
    vkb::PhysicalDeviceSelector physicaldeviceselector(bootstrapinstance);
    auto physicaldeviceselectorresult = physicaldeviceselector
        .set_minimum_version(1, 4)
        .set_surface(windowsurface)
        .set_required_features_12(features12)
        .set_required_features_13(features13)
        .select();
    if(!physicaldeviceselectorresult) {
        std::cerr << "Failed to select Physical device: " << physicaldeviceselectorresult.error().message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    vkb::PhysicalDevice bootstrapphysicaldevice = physicaldeviceselectorresult.value();
    std::cout << "Selected physical device name: " << bootstrapphysicaldevice.name << std::endl;

    //LOGICAL DEVICE CREATION
    vkb::DeviceBuilder devicebuilder(bootstrapphysicaldevice);
    auto logicaldeviceresult = devicebuilder
        .build();
    if(!logicaldeviceresult) {
        std::cerr << "Failed to create Logical device: " << logicaldeviceresult.error().message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    bootstraplogicaldevice = logicaldeviceresult.value();
    vulkandevice = bootstraplogicaldevice.device;
    std::cout << "Logical device created." << std::endl;
    deletionqueue.push([this]() { vkb::destroy_device(bootstraplogicaldevice); });

    //QUEUE
    auto graphicsqueueresult = bootstraplogicaldevice.get_queue(vkb::QueueType::graphics);
    if(!graphicsqueueresult) {
        std::cerr << "Failed to get graphics queue: " << graphicsqueueresult.error().message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    vulkangraphicsqueue = graphicsqueueresult.value();
    auto graphicsqueuefamilyindexresult = bootstraplogicaldevice.get_queue_index(vkb::QueueType::graphics);
    if(!graphicsqueuefamilyindexresult) {
        std::cerr << "Failed to get graphics queue family index: " << graphicsqueuefamilyindexresult.error().message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    graphicsqueuefamilyindex = graphicsqueuefamilyindexresult.value();
    std::cout << "Graphics queue obtained: " << graphicsqueuefamilyindex << std::endl;
    return true;
}

void LodosContext::cleanup() {
    deletionqueue.flush();
}

VkDevice LodosContext::getDevice() const {
    return vulkandevice;
}

const vkb::Device& LodosContext::getBootstrapDevice() const {
    return bootstraplogicaldevice;
}

VkQueue LodosContext::getGraphicsQueue() const {
    return vulkangraphicsqueue;
}

uint32_t LodosContext::getGraphicsQueueFamilyIndex() const {
    return graphicsqueuefamilyindex;
}

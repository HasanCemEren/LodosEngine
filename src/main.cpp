#include <iostream>
#include <cstdlib>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include "VkBootstrap.h"
#include <deque>
#include <functional>
#include <ranges>
#include <cstdint>
#include <vector>

const uint32_t SCREEN_WIDTH = 800;
const uint32_t SCREEN_HEIGHT = 600;

struct DeletionQueue {
    std::deque<std::function<void()>> deleters;
    void push(std::function<void()> function) {
        deleters.push_back(function);
    }

    void flush() {
        for(auto& deleter : std::views::reverse(deleters)) {
            deleter(); 
        }
        deleters.clear();
    }
};

int main() {
    DeletionQueue deletionqueue;
//SDL WINDOW
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL can't be initialized: " << SDL_GetError() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    deletionqueue.push([=]() { SDL_Quit(); });
    SDL_Window* window = SDL_CreateWindow("Lodos", SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_VULKAN);
    if(window == nullptr) {
        std::cerr << "Window can't be created: " << SDL_GetError() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    std::cout << "Window Created: " << SDL_GetCurrentVideoDriver() << std::endl;
    deletionqueue.push([=]() { SDL_DestroyWindow(window); });

//INSTANCE CREATION
    vkb::InstanceBuilder instancebuilder;
    auto instanceresult = instancebuilder
        .set_app_name("Lodos")
        .require_api_version(1, 4, 0)
        .request_validation_layers(true)
        .use_default_debug_messenger()
        .build();
    if(!instanceresult) {
        std::cerr << "Failed to create Vulkan instance: " << instanceresult.error().message() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    vkb::Instance bootstrapinstance = instanceresult.value();
    VkInstance vulkaninstance = bootstrapinstance.instance;
    std::cout << "Vulkan instance created." << std::endl;
    deletionqueue.push([=]() { vkb::destroy_instance(bootstrapinstance); });

//SURFACE CREATION
    VkSurfaceKHR windowsurface = VK_NULL_HANDLE;
    if(!SDL_Vulkan_CreateSurface(window, vulkaninstance, nullptr, &windowsurface)) {
        std::cerr << "Failed to create surface: " << SDL_GetError() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    std::cout << "Surface created." << std::endl;
    deletionqueue.push([=]() { SDL_Vulkan_DestroySurface(vulkaninstance, windowsurface, nullptr); });

//PHYSICAL DEVICE FEATURE SELECTION
    VkPhysicalDeviceVulkan12Features features12{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
        features12.bufferDeviceAddress = VK_TRUE;
        features12.descriptorIndexing = VK_TRUE;
    VkPhysicalDeviceVulkan13Features features13{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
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
        return EXIT_FAILURE;
    }
    vkb::PhysicalDevice bootstrapphysicaldevice = physicaldeviceselectorresult.value();
    VkPhysicalDevice vulkanphysicaldevice = bootstrapphysicaldevice.physical_device;
    std::cout << "Selected physical device name: " << bootstrapphysicaldevice.name << std::endl;
    
//LOGICAL DEVICE CREATION
    vkb::DeviceBuilder devicebuilder(bootstrapphysicaldevice);
    auto logicaldeviceresult = devicebuilder
    .build();
    if(!logicaldeviceresult) {
        std::cerr << "Failed to create Logical device: " << logicaldeviceresult.error().message() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    vkb::Device bootstraplogicaldevice = logicaldeviceresult.value();
    VkDevice vulkandevice = bootstraplogicaldevice.device;
    std::cout << "logical device created. " << std::endl;
    deletionqueue.push([=]() { vkb::destroy_device(bootstraplogicaldevice); });

//QUEUE
    auto graphicsqueueresult = bootstraplogicaldevice.get_queue(vkb::QueueType::graphics);    
    if(!graphicsqueueresult) {
        std::cerr << "Failed to get graphics queue: " << graphicsqueueresult.error().message() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    VkQueue vulkangraphicsqueue = graphicsqueueresult.value();
    auto graphicsqueuefamilyindexresult = bootstraplogicaldevice.get_queue_index(vkb::QueueType::graphics);
    if(!graphicsqueuefamilyindexresult) {
        std::cerr << "Failed to get graphics queue family index: " << graphicsqueuefamilyindexresult.error().message() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    uint32_t graphicsqueuefamilyindex = graphicsqueuefamilyindexresult.value();
    std::cout << "Graphics queue obtained: " << graphicsqueuefamilyindex << std::endl;

//SWAPCHAIN
    vkb::SwapchainBuilder swapchainbuilder(bootstraplogicaldevice);
    VkSurfaceFormatKHR surfaceformat{ .format = VK_FORMAT_B8G8R8A8_UNORM, .colorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR };
    auto swapchainresult = swapchainbuilder
    .set_desired_format(surfaceformat)
    .set_desired_present_mode(VK_PRESENT_MODE_FIFO_KHR)
    .set_desired_extent(SCREEN_WIDTH, SCREEN_HEIGHT)
    .build();
    if(!swapchainresult) {
        std::cerr << "Failed to create swapchain: " << swapchainresult.error().message() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    vkb::Swapchain bootstrapswapchain = swapchainresult.value();
    VkSwapchainKHR vulkanswapchain = bootstrapswapchain.swapchain;
    std::cout << "Swapchain created: " << bootstrapswapchain.image_count << " images, " << bootstrapswapchain.extent.width << "x" << bootstrapswapchain.extent.height << std::endl;
    deletionqueue.push([=]() { vkb::destroy_swapchain(bootstrapswapchain); });

//IMAGE VIEW
    auto imagesresult = bootstrapswapchain.get_images();
    auto imageviewsresult = bootstrapswapchain.get_image_views();
    if(!imagesresult || !imageviewsresult) {
        const auto& error = !imagesresult ? imagesresult.error() : imageviewsresult.error();
        std::cerr << "Failed to get swapchain images/imageviews: " << error.message() << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    std::vector<VkImage> swapchainimages = imagesresult.value();
    std::vector<VkImageView> swapchainimageviews = imageviewsresult.value();
    deletionqueue.push([=]() mutable { bootstrapswapchain.destroy_image_views(swapchainimageviews); });
    std::cout << "Swapchain images: " << swapchainimages.size() << ", image views: " << swapchainimageviews.size() << std::endl;

//COMMAND POOL / BUFFER
    //-> POOL
    VkCommandPool vulkancommandpool = VK_NULL_HANDLE;
    VkCommandPoolCreateInfo commandpoolinfo{};
        commandpoolinfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        commandpoolinfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        commandpoolinfo.queueFamilyIndex = graphicsqueuefamilyindex;
    auto commandpoolresult = vkCreateCommandPool(vulkandevice, &commandpoolinfo, nullptr, &vulkancommandpool);
    if(commandpoolresult != VK_SUCCESS) {
        std::cerr << "Failed to create command pool: " << commandpoolresult << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    deletionqueue.push([=]() { vkDestroyCommandPool(vulkandevice, vulkancommandpool, nullptr); });
    //-> BUFFER
    VkCommandBuffer vulkancommandbuffer = VK_NULL_HANDLE;
    VkCommandBufferAllocateInfo commandbufferinfo{};
        commandbufferinfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commandbufferinfo.commandPool = vulkancommandpool;
        commandbufferinfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandbufferinfo.commandBufferCount = 1;
    auto commandbufferresult = vkAllocateCommandBuffers(vulkandevice, &commandbufferinfo, &vulkancommandbuffer);
    if(commandbufferresult != VK_SUCCESS) {
        std::cerr << "Failed to create command buffer: " << commandbufferresult << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    std::cout << "Command pool & command buffer created." << std::endl;

//SYNC STRUCTS
    //-> FENCE
    VkFence vulkanfence = VK_NULL_HANDLE;
    VkFenceCreateInfo fenceinfo{};
        fenceinfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceinfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    auto fenceresult = vkCreateFence(vulkandevice, &fenceinfo, nullptr, &vulkanfence);
    if(fenceresult != VK_SUCCESS) {
        std::cerr << "Failed to create fence: " << fenceresult << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    deletionqueue.push([=]() { vkDestroyFence(vulkandevice, vulkanfence, nullptr); });
    //-> SEMAPHORE
    //-->RENDER FINISHED SEMAPHORE
    std::vector<VkSemaphore> renderfinishedsemaphores = {};
    renderfinishedsemaphores.resize(bootstrapswapchain.image_count);
    VkSemaphoreCreateInfo semaphoreinfo{};
        semaphoreinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkResult renderfinishedsemaphoreresult = VK_ERROR_UNKNOWN;
    for(VkSemaphore& semaphore : renderfinishedsemaphores) {
        renderfinishedsemaphoreresult = vkCreateSemaphore(vulkandevice, &semaphoreinfo, nullptr, &semaphore);
        if(renderfinishedsemaphoreresult != VK_SUCCESS) {
            std::cerr << "Failed to create render finished semaphores: " << renderfinishedsemaphoreresult << std::endl;
            deletionqueue.flush();
            return EXIT_FAILURE;
        }
        deletionqueue.push([vulkandevice, semaphore]() { vkDestroySemaphore(vulkandevice, semaphore, nullptr); });
    }
    //-->IMAGE AVAILABLE SEMAPHORE
    VkSemaphore imageavailablesemaphore = VK_NULL_HANDLE;
    auto imageavailablesemaphoreresult = vkCreateSemaphore(vulkandevice, &semaphoreinfo, nullptr, &imageavailablesemaphore);
    if(imageavailablesemaphoreresult != VK_SUCCESS) {
        std::cerr << "Failed to create image available semaphore: " << imageavailablesemaphoreresult << std::endl;
        deletionqueue.flush();
        return EXIT_FAILURE;
    }
    deletionqueue.push([vulkandevice, imageavailablesemaphore]() { vkDestroySemaphore(vulkandevice, imageavailablesemaphore, nullptr); });
    std::cout << "Sync objects created." << std::endl;

//MAIN LOOP
    bool running = true;
    SDL_Event event;
    

    uint32_t imageindex = {};
    VkResult acquireimageresult = VK_ERROR_UNKNOWN;
    while(running) {
        while(SDL_PollEvent(&event)) {
            if(event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }
        
        vkWaitForFences(vulkandevice, 1, &vulkanfence, VK_TRUE, UINT64_MAX);
        acquireimageresult = vkAcquireNextImageKHR(vulkandevice, vulkanswapchain, UINT64_MAX, imageavailablesemaphore, VK_NULL_HANDLE, &imageindex); 
        if(acquireimageresult != VK_SUCCESS && acquireimageresult != VK_SUBOPTIMAL_KHR) {
            std::cerr << "Failed to acquire next image: " << acquireimageresult << std::endl;
            deletionqueue.flush();
            return EXIT_FAILURE;
        }
        vkResetFences(vulkandevice, 1, &vulkanfence);
        vkResetCommandBuffer(vulkancommandbuffer, 0);
        VkCommandBufferBeginInfo commandbufferbegininfo = {};
            commandbufferbegininfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            commandbufferbegininfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(vulkancommandbuffer, &commandbufferbegininfo);
        //-->BARRIER-1
        VkImageMemoryBarrier2 imagememorybarrier = {};
            imagememorybarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
            imagememorybarrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            imagememorybarrier.srcAccessMask = 0;
            imagememorybarrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            imagememorybarrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            imagememorybarrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; 
            imagememorybarrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            imagememorybarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            imagememorybarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            imagememorybarrier.image = swapchainimages[imageindex];
            imagememorybarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            imagememorybarrier.subresourceRange.baseMipLevel = 0;
            imagememorybarrier.subresourceRange.levelCount = 1;
            imagememorybarrier.subresourceRange.baseArrayLayer = 0;
            imagememorybarrier.subresourceRange.layerCount = 1;
        VkDependencyInfo dependencyinfo = {};
            dependencyinfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
            dependencyinfo.imageMemoryBarrierCount = 1;
            dependencyinfo.pImageMemoryBarriers = &imagememorybarrier;
        vkCmdPipelineBarrier2(vulkancommandbuffer, &dependencyinfo);
       
        VkRenderingAttachmentInfo renderingattachmentinfo = {}; 
            renderingattachmentinfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
            renderingattachmentinfo.imageView = swapchainimageviews[imageindex];
            renderingattachmentinfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            renderingattachmentinfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            renderingattachmentinfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            renderingattachmentinfo.clearValue.color.float32[0] = 0.0f;
            renderingattachmentinfo.clearValue.color.float32[1] = 0.5f;
            renderingattachmentinfo.clearValue.color.float32[2] = 0.5f;
            renderingattachmentinfo.clearValue.color.float32[3] = 1.0f;
        VkRenderingInfo renderinginfo = {};
            renderinginfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
            renderinginfo.renderArea.offset.x = 0;
            renderinginfo.renderArea.offset.y = 0;
            renderinginfo.renderArea.extent = bootstrapswapchain.extent;
            renderinginfo.layerCount = 1;
            renderinginfo.colorAttachmentCount = 1;
            renderinginfo.pColorAttachments = &renderingattachmentinfo;
        vkCmdBeginRendering(vulkancommandbuffer, &renderinginfo);
        vkCmdEndRendering(vulkancommandbuffer);
        
        //--> BARRIER-2
        VkImageMemoryBarrier2 presentimagememorybarrier = {};
            presentimagememorybarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
            presentimagememorybarrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            presentimagememorybarrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            presentimagememorybarrier.dstAccessMask = VK_ACCESS_2_NONE;
            presentimagememorybarrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
            presentimagememorybarrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; 
            presentimagememorybarrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
            presentimagememorybarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            presentimagememorybarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            presentimagememorybarrier.image = swapchainimages[imageindex];
            presentimagememorybarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            presentimagememorybarrier.subresourceRange.baseMipLevel = 0;
            presentimagememorybarrier.subresourceRange.levelCount = 1;
            presentimagememorybarrier.subresourceRange.baseArrayLayer = 0;
            presentimagememorybarrier.subresourceRange.layerCount = 1;
        VkDependencyInfo presentdependencyinfo = {};
            presentdependencyinfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
            presentdependencyinfo.imageMemoryBarrierCount = 1;
            presentdependencyinfo.pImageMemoryBarriers = &presentimagememorybarrier;
        vkCmdPipelineBarrier2(vulkancommandbuffer, &presentdependencyinfo);
        
        auto endcommandbufferresult = vkEndCommandBuffer(vulkancommandbuffer);
        if(endcommandbufferresult != VK_SUCCESS) {
            std::cerr << "Failed to end command buffer: " << endcommandbufferresult << std::endl;
            deletionqueue.flush();
            return EXIT_FAILURE;
        }
        //-->SUBMIT
        VkCommandBufferSubmitInfo commandbuffersubmitinfo = {};
            commandbuffersubmitinfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
            commandbuffersubmitinfo.commandBuffer = vulkancommandbuffer;
        VkSemaphoreSubmitInfo waitsemaphoresubmitinfo = {};
            waitsemaphoresubmitinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
            waitsemaphoresubmitinfo.semaphore = imageavailablesemaphore;
            waitsemaphoresubmitinfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSemaphoreSubmitInfo signalsemaphoresubmitinfo = {};
            signalsemaphoresubmitinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
            signalsemaphoresubmitinfo.semaphore = renderfinishedsemaphores[imageindex];
            signalsemaphoresubmitinfo.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkSubmitInfo2 submitinfo = {};
            submitinfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
            submitinfo.waitSemaphoreInfoCount = 1;
            submitinfo.pWaitSemaphoreInfos = &waitsemaphoresubmitinfo;
            submitinfo.commandBufferInfoCount = 1;
            submitinfo.pCommandBufferInfos = &commandbuffersubmitinfo;
            submitinfo.signalSemaphoreInfoCount = 1;
            submitinfo.pSignalSemaphoreInfos = &signalsemaphoresubmitinfo;
        vkQueueSubmit2(vulkangraphicsqueue, 1, &submitinfo, vulkanfence);
        
        //-->PRESENT
        VkPresentInfoKHR presentinfo = {};
            presentinfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
            presentinfo.waitSemaphoreCount = 1;
            presentinfo.pWaitSemaphores = &renderfinishedsemaphores[imageindex];
            presentinfo.swapchainCount = 1;
            presentinfo.pSwapchains = &vulkanswapchain;
            presentinfo.pImageIndices = &imageindex;
        auto queuepresentresult = vkQueuePresentKHR(vulkangraphicsqueue, &presentinfo);
        if(queuepresentresult != VK_SUCCESS && queuepresentresult != VK_SUBOPTIMAL_KHR) {
            std::cerr << "Failed to present queue: " << queuepresentresult << std::endl;
            deletionqueue.flush();
            return EXIT_FAILURE;
        }
    }   

//CLEAN-UP
    vkDeviceWaitIdle(vulkandevice);
    deletionqueue.flush();
    
    return 0;
}
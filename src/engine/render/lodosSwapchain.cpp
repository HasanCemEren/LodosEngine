#include <iostream>
#include "engine/render/lodosSwapchain.h"

bool LodosSwapchain::init(const LodosContext& context, uint32_t width, uint32_t height) {
    vulkandevice = context.getDevice();

    //SWAPCHAIN
    vkb::SwapchainBuilder swapchainbuilder(context.getBootstrapDevice());
    VkSurfaceFormatKHR surfaceformat{ .format = VK_FORMAT_B8G8R8A8_UNORM, .colorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR };
    auto swapchainresult = swapchainbuilder
        .set_desired_format(surfaceformat)
        .set_desired_present_mode(VK_PRESENT_MODE_FIFO_KHR)
        .set_desired_extent(width, height)
        .build();
    if(!swapchainresult) {
        std::cerr << "Failed to create swapchain: " << swapchainresult.error().message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    bootstrapswapchain = swapchainresult.value();
    vulkanswapchain = bootstrapswapchain.swapchain;
    std::cout << "Swapchain created: " << bootstrapswapchain.image_count << " images, " << bootstrapswapchain.extent.width << "x" << bootstrapswapchain.extent.height << std::endl;
    deletionqueue.push([this]() { vkb::destroy_swapchain(bootstrapswapchain); });

    //IMAGE VIEW
    auto imagesresult = bootstrapswapchain.get_images();
    auto imageviewsresult = bootstrapswapchain.get_image_views();
    if(!imagesresult || !imageviewsresult) {
        const auto& error = !imagesresult ? imagesresult.error() : imageviewsresult.error();
        std::cerr << "Failed to get swapchain images/imageviews: " << error.message() << std::endl;
        deletionqueue.flush();
        return false;
    }
    swapchainimages = imagesresult.value();
    swapchainimageviews = imageviewsresult.value();
    deletionqueue.push([this]() { bootstrapswapchain.destroy_image_views(swapchainimageviews); });
    std::cout << "Swapchain images: " << swapchainimages.size() << ", image views: " << swapchainimageviews.size() << std::endl;

    VkSemaphoreCreateInfo semaphoreinfo{};
        semaphoreinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    //-> RENDER FINISHED SEMAPHORES (one per swapchain image)
    renderfinishedsemaphores.resize(bootstrapswapchain.image_count);
    VkResult renderfinishedsemaphoreresult = VK_ERROR_UNKNOWN;
    for(VkSemaphore& semaphore : renderfinishedsemaphores) {
        renderfinishedsemaphoreresult = vkCreateSemaphore(vulkandevice, &semaphoreinfo, nullptr, &semaphore);
        if(renderfinishedsemaphoreresult != VK_SUCCESS) {
            std::cerr << "Failed to create render finished semaphores: " << renderfinishedsemaphoreresult << std::endl;
            deletionqueue.flush();
            return false;
        }
        deletionqueue.push([this, semaphore]() { vkDestroySemaphore(vulkandevice, semaphore, nullptr); });
    }
    return true;
}

void LodosSwapchain::cleanup() {
    deletionqueue.flush();
}

VkSwapchainKHR LodosSwapchain::getSwapchain() const {
    return vulkanswapchain;
}

VkFormat LodosSwapchain::getImageFormat() const {
    return bootstrapswapchain.image_format;
}

VkExtent2D LodosSwapchain::getExtent() const {
    return bootstrapswapchain.extent;
}

VkImage LodosSwapchain::getImage(uint32_t imageindex) const {
    return swapchainimages[imageindex];
}

VkImageView LodosSwapchain::getImageView(uint32_t imageindex) const {
    return swapchainimageviews[imageindex];
}

VkSemaphore LodosSwapchain::getRenderFinishedSemaphore(uint32_t imageindex) const {
    return renderfinishedsemaphores[imageindex];
}

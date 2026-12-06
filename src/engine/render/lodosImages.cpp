#include "engine/render/lodosImages.h"

void transitionImage(VkCommandBuffer commandbuffer, VkImage image, VkImageLayout oldimagelayout, VkImageLayout newimagelayout, VkPipelineStageFlags2 sourcestage, VkAccessFlags2 sourceaccess, VkPipelineStageFlags2 destinationstage, VkAccessFlags2 destinationaccess) {
    VkImageMemoryBarrier2 imagememorybarrier = {};
        imagememorybarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        imagememorybarrier.srcStageMask = sourcestage;
        imagememorybarrier.srcAccessMask = sourceaccess;
        imagememorybarrier.dstAccessMask = destinationaccess;
        imagememorybarrier.dstStageMask = destinationstage;
        imagememorybarrier.oldLayout = oldimagelayout; 
        imagememorybarrier.newLayout = newimagelayout;
        imagememorybarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imagememorybarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imagememorybarrier.image = image;
        imagememorybarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imagememorybarrier.subresourceRange.baseMipLevel = 0;
        imagememorybarrier.subresourceRange.levelCount = 1;
        imagememorybarrier.subresourceRange.baseArrayLayer = 0;
        imagememorybarrier.subresourceRange.layerCount = 1;
    VkDependencyInfo dependencyinfo = {};
        dependencyinfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependencyinfo.imageMemoryBarrierCount = 1;
        dependencyinfo.pImageMemoryBarriers = &imagememorybarrier;
    vkCmdPipelineBarrier2(commandbuffer, &dependencyinfo);
}
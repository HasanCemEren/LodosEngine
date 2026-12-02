#pragma once
#include <vulkan/vulkan.h>

void transitionImage(VkCommandBuffer commandbuffer, VkImage image, VkImageLayout oldimagelayout, VkImageLayout newimagelayout, VkPipelineStageFlags2 sourcestage, VkAccessFlags2 sourceaccess, VkPipelineStageFlags2 destinationstage, VkAccessFlags2 destinationaccess);

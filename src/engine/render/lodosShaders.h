#pragma once
#include <string>
#include <vulkan/vulkan.h>

bool loadShaderModule(VkDevice device, const std::string& filepath, VkShaderModule& shadermodule);


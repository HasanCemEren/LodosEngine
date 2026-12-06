#include "engine/render/lodosShaders.h"
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

bool loadShaderModule(VkDevice device, const std::string& filepath, VkShaderModule& shadermodule) {
    std::ifstream file(filepath, std::ios::ate | std::ios::binary);
    if(!file.is_open()) {
        std::cerr << "Failed to open shader file: " << filepath << std::endl;
        return false;
    }
    size_t filesize = static_cast<size_t>(file.tellg());
    std::vector<uint32_t> code(filesize / sizeof(uint32_t));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(code.data()), filesize);
    if(!file) {
        std::cerr << "Failed to read shader file: " << filepath << std::endl;
        return false;
    }

    VkShaderModuleCreateInfo shadermoduleinfo = {};
        shadermoduleinfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shadermoduleinfo.codeSize = filesize;
        shadermoduleinfo.pCode = code.data();
    VkResult shadermoduleresult = vkCreateShaderModule(device, &shadermoduleinfo, nullptr, &shadermodule);
    if(shadermoduleresult != VK_SUCCESS) {
        std::cerr << "Failed to create shader module: " << shadermoduleresult << std::endl;
        return false;
    }
    return true;
}

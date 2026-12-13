#include <string>
#include <iostream>
#include "engine/render/lodosRenderer.h"
#include "engine/render/lodosImages.h"
#include "engine/render/lodosShaders.h"

bool LodosRenderer::init(const LodosContext& context, const LodosSwapchain& swapchain) {
    vulkandevice = context.getDevice();

    //COMMAND POOL
    VkCommandPoolCreateInfo commandpoolinfo{};
        commandpoolinfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        commandpoolinfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        commandpoolinfo.queueFamilyIndex = context.getGraphicsQueueFamilyIndex();
    auto commandpoolresult = vkCreateCommandPool(vulkandevice, &commandpoolinfo, nullptr, &vulkancommandpool);
    if(commandpoolresult != VK_SUCCESS) {
        std::cerr << "Failed to create command pool: " << commandpoolresult << std::endl;
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { vkDestroyCommandPool(vulkandevice, vulkancommandpool, nullptr); });
    std::cout << "Command pool created." << std::endl;

    //PER-FRAME RESOURCES
    //--> CREATE INFO STRUCTS (reused for every frame)
    VkCommandBufferAllocateInfo commandbufferinfo{};
        commandbufferinfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commandbufferinfo.commandPool = vulkancommandpool;
        commandbufferinfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandbufferinfo.commandBufferCount = 1;
    VkFenceCreateInfo fenceinfo{};
        fenceinfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceinfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkSemaphoreCreateInfo semaphoreinfo{};
        semaphoreinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    //--> COMMAND BUFFER, FENCE, IMAGE AVAILABLE SEMAPHORE (one set per frame in flight)
    for(FrameData& frame : frames) {
        auto framecommandbufferresult = vkAllocateCommandBuffers(vulkandevice, &commandbufferinfo, &frame.commandbuffer);
        if(framecommandbufferresult != VK_SUCCESS) {
            std::cerr << "Failed to allocate frame command buffers: " << framecommandbufferresult << std::endl;
            deletionqueue.flush();
            return false;
        }
        auto framefenceresult = vkCreateFence(vulkandevice, &fenceinfo, nullptr, &frame.fence);
        if(framefenceresult != VK_SUCCESS) {
            std::cerr << "Failed to create frame fences: " << framefenceresult << std::endl;
            deletionqueue.flush();
            return false;
        }
        VkFence createdfence = frame.fence;
        deletionqueue.push([this, createdfence]() { vkDestroyFence(vulkandevice, createdfence, nullptr); });
        auto frameimageavailableresult = vkCreateSemaphore(vulkandevice, &semaphoreinfo, nullptr, &frame.imageavailablesemaphore);
        if(frameimageavailableresult != VK_SUCCESS) {
            std::cerr << "Failed to create frame semaphore: " << frameimageavailableresult << std::endl;
            deletionqueue.flush();
            return false;
        }
        VkSemaphore createdsemaphore = frame.imageavailablesemaphore;
        deletionqueue.push([this, createdsemaphore]() { vkDestroySemaphore(vulkandevice, createdsemaphore, nullptr); });
    }
    std::cout << "Frame resources created: " << FRAMES_IN_FLIGHT << " frames in flight." << std::endl;
    //-> Load Shaders
    //--> Vertex Shader
    std::string shaderdirectory = SHADERDIRECTORY;
    auto vertexshadermoduleresult = loadShaderModule(vulkandevice, shaderdirectory + "/lodosTriangle.vert.spv", vertexshadermodule);
    if(!vertexshadermoduleresult) {
        std::cerr << "Failed to load vertex shader module." << std::endl;
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { vkDestroyShaderModule(vulkandevice, vertexshadermodule, nullptr); });
    //--> Fragment Shader
    auto fragmentshadermoduleresult = loadShaderModule(vulkandevice, shaderdirectory + "/lodosTriangle.frag.spv", fragmentshadermodule);
    if(!fragmentshadermoduleresult) {
        std::cerr << "Failed to load fragment shader module." << std::endl;
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { vkDestroyShaderModule(vulkandevice, fragmentshadermodule, nullptr); });
    std::cout << "Shader modules created." << std::endl;
    //-> Pipeline Layout
    VkPipelineLayoutCreateInfo pipelinelayoutinfo = {};
        pipelinelayoutinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    VkResult pipelinelayoutresult = vkCreatePipelineLayout(vulkandevice, &pipelinelayoutinfo, nullptr, &pipelinelayout);
    if(pipelinelayoutresult != VK_SUCCESS) {
        std::cerr << "Failed to create pipeline layout: " << pipelinelayoutresult << std::endl;
        deletionqueue.flush();
        return false;        
    }
    deletionqueue.push([this]() { vkDestroyPipelineLayout(vulkandevice, pipelinelayout, nullptr); });
    std::cout << "Pipeline layout created." << std::endl;
    //-> PIPELINE
    //--> 1: Shader stages
    VkPipelineShaderStageCreateInfo vertexstageinfo = {};
        vertexstageinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertexstageinfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertexstageinfo.module = vertexshadermodule;
        vertexstageinfo.pName = "main";
    VkPipelineShaderStageCreateInfo fragmentstageinfo = {};
        fragmentstageinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragmentstageinfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragmentstageinfo.module = fragmentshadermodule;
        fragmentstageinfo.pName = "main";
    std::array<VkPipelineShaderStageCreateInfo, 2> shaderstages = { vertexstageinfo, fragmentstageinfo };
    //--> 2: Vertex input & input assembly
    VkPipelineVertexInputStateCreateInfo vertexinputinfo = {};
        vertexinputinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    VkPipelineInputAssemblyStateCreateInfo inputassemblyinfo = {};
        inputassemblyinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputassemblyinfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    //--> 3: Viewport & Dynamic status
    VkPipelineViewportStateCreateInfo viewportinfo = {};
        viewportinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportinfo.viewportCount = 1;
        viewportinfo.scissorCount = 1;
    std::array<VkDynamicState, 2> dynamicstates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicstateinfo = {};
        dynamicstateinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicstateinfo.dynamicStateCount = static_cast<uint32_t>(dynamicstates.size());
        dynamicstateinfo.pDynamicStates = dynamicstates.data();
    //--> 4: Rasterization & multisample
    VkPipelineRasterizationStateCreateInfo rasterizationinfo = {};
        rasterizationinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizationinfo.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizationinfo.cullMode = VK_CULL_MODE_BACK_BIT;
        rasterizationinfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rasterizationinfo.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo multisampleinfo = {};
        multisampleinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampleinfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    //--> 5: Color blend
    VkPipelineColorBlendAttachmentState colorblendattachment = {};
        colorblendattachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colorblendattachment.blendEnable = VK_FALSE;
    VkPipelineColorBlendStateCreateInfo colorblendinfo = {};
        colorblendinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorblendinfo.attachmentCount = 1;
        colorblendinfo.pAttachments = &colorblendattachment;
    //--> 6: PIPELINE CREATION
    VkFormat swapchainimageformat = swapchain.getImageFormat();
    VkPipelineRenderingCreateInfo pipelinerenderinginfo = {};
        pipelinerenderinginfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        pipelinerenderinginfo.colorAttachmentCount = 1;
        pipelinerenderinginfo.pColorAttachmentFormats = &swapchainimageformat;
    VkGraphicsPipelineCreateInfo graphicspipelineinfo = {};
        graphicspipelineinfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        graphicspipelineinfo.pNext = &pipelinerenderinginfo;
        graphicspipelineinfo.stageCount = static_cast<uint32_t>(shaderstages.size());
        graphicspipelineinfo.pStages = shaderstages.data();
        graphicspipelineinfo.pVertexInputState = &vertexinputinfo;
        graphicspipelineinfo.pInputAssemblyState = &inputassemblyinfo;
        graphicspipelineinfo.pViewportState = &viewportinfo;
        graphicspipelineinfo.pRasterizationState = &rasterizationinfo;
        graphicspipelineinfo.pMultisampleState = &multisampleinfo;
        graphicspipelineinfo.pColorBlendState = &colorblendinfo;
        graphicspipelineinfo.pDynamicState = &dynamicstateinfo;
        graphicspipelineinfo.layout = pipelinelayout;
    auto graphicspipelineresult = vkCreateGraphicsPipelines(vulkandevice, VK_NULL_HANDLE, 1, &graphicspipelineinfo, nullptr, &graphicspipeline);
    if(graphicspipelineresult != VK_SUCCESS) {
        std::cerr << "Failed to create graphics pipeline: " << graphicspipelineresult << std::endl;
        deletionqueue.flush();
        return false;
    }
    deletionqueue.push([this]() { vkDestroyPipeline(vulkandevice, graphicspipeline, nullptr); });
    std::cout << "Graphics pipeline created." << std::endl;
    return true;
}

FrameResult LodosRenderer::drawFrame(const LodosContext& context, const LodosSwapchain& swapchain) {
    VkQueue vulkangraphicsqueue = context.getGraphicsQueue();
    VkSwapchainKHR vulkanswapchain = swapchain.getSwapchain();
    VkExtent2D swapchainextent = swapchain.getExtent();
    uint32_t imageindex = 0;
    VkResult acquireimageresult = VK_ERROR_UNKNOWN;
    FrameData& currentframe = frames[framenumber % FRAMES_IN_FLIGHT];
    vkWaitForFences(vulkandevice, 1, &currentframe.fence, VK_TRUE, UINT64_MAX);
    acquireimageresult = vkAcquireNextImageKHR(vulkandevice, vulkanswapchain, UINT64_MAX, currentframe.imageavailablesemaphore, VK_NULL_HANDLE, &imageindex);
    if(acquireimageresult == VK_ERROR_OUT_OF_DATE_KHR) {
        return FrameResult::OUT_OF_DATE;
    }
    if(acquireimageresult != VK_SUCCESS && acquireimageresult != VK_SUBOPTIMAL_KHR) {
        std::cerr << "Failed to acquire next image: " << acquireimageresult << std::endl;
        return FrameResult::FAILED;
    }
    vkResetFences(vulkandevice, 1, &currentframe.fence);
    vkResetCommandBuffer(currentframe.commandbuffer, 0);
    VkCommandBufferBeginInfo commandbufferbegininfo = {};
        commandbufferbegininfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        commandbufferbegininfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(currentframe.commandbuffer, &commandbufferbegininfo);
    //-->BARRIER-1
    transitionImage(currentframe.commandbuffer, swapchain.getImage(imageindex), VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    VkRenderingAttachmentInfo renderingattachmentinfo = {};
        renderingattachmentinfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        renderingattachmentinfo.imageView = swapchain.getImageView(imageindex);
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
        renderinginfo.renderArea.extent = swapchainextent;
        renderinginfo.layerCount = 1;
        renderinginfo.colorAttachmentCount = 1;
        renderinginfo.pColorAttachments = &renderingattachmentinfo;
    vkCmdBeginRendering(currentframe.commandbuffer, &renderinginfo);
    vkCmdBindPipeline(currentframe.commandbuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicspipeline);
    VkViewport viewport = {};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(swapchainextent.width);
        viewport.height = static_cast<float>(swapchainextent.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
    vkCmdSetViewport(currentframe.commandbuffer, 0, 1, &viewport);
    VkRect2D scissor = {};
        scissor.offset.x = 0;
        scissor.offset.y = 0;
        scissor.extent = swapchainextent;
    vkCmdSetScissor(currentframe.commandbuffer, 0, 1, &scissor);
    vkCmdDraw(currentframe.commandbuffer, 3, 1, 0, 0);
    vkCmdEndRendering(currentframe.commandbuffer);

    //-->BARRIER-2
    transitionImage(currentframe.commandbuffer, swapchain.getImage(imageindex), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE);
    auto endcommandbufferresult = vkEndCommandBuffer(currentframe.commandbuffer);
    if(endcommandbufferresult != VK_SUCCESS) {
        std::cerr << "Failed to end command buffer: " << endcommandbufferresult << std::endl;
        return FrameResult::FAILED;
    }
    //-->SUBMIT
    VkSemaphore renderfinishedsemaphore = swapchain.getRenderFinishedSemaphore(imageindex);
    VkCommandBufferSubmitInfo commandbuffersubmitinfo = {};
        commandbuffersubmitinfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
        commandbuffersubmitinfo.commandBuffer = currentframe.commandbuffer;
    VkSemaphoreSubmitInfo waitsemaphoresubmitinfo = {};
        waitsemaphoresubmitinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        waitsemaphoresubmitinfo.semaphore = currentframe.imageavailablesemaphore;
        waitsemaphoresubmitinfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSemaphoreSubmitInfo signalsemaphoresubmitinfo = {};
        signalsemaphoresubmitinfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        signalsemaphoresubmitinfo.semaphore = renderfinishedsemaphore;
        signalsemaphoresubmitinfo.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 submitinfo = {};
        submitinfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submitinfo.waitSemaphoreInfoCount = 1;
        submitinfo.pWaitSemaphoreInfos = &waitsemaphoresubmitinfo;
        submitinfo.commandBufferInfoCount = 1;
        submitinfo.pCommandBufferInfos = &commandbuffersubmitinfo;
        submitinfo.signalSemaphoreInfoCount = 1;
        submitinfo.pSignalSemaphoreInfos = &signalsemaphoresubmitinfo;
    vkQueueSubmit2(vulkangraphicsqueue, 1, &submitinfo, currentframe.fence);

    //-->PRESENT
    VkPresentInfoKHR presentinfo = {};
        presentinfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentinfo.waitSemaphoreCount = 1;
        presentinfo.pWaitSemaphores = &renderfinishedsemaphore;
        presentinfo.swapchainCount = 1;
        presentinfo.pSwapchains = &vulkanswapchain;
        presentinfo.pImageIndices = &imageindex;
    auto queuepresentresult = vkQueuePresentKHR(vulkangraphicsqueue, &presentinfo);
    if(queuepresentresult == VK_ERROR_OUT_OF_DATE_KHR || queuepresentresult == VK_SUBOPTIMAL_KHR) {
        framenumber++;
        return FrameResult::OUT_OF_DATE;
    }
    if(queuepresentresult != VK_SUCCESS && queuepresentresult != VK_SUBOPTIMAL_KHR) {
        std::cerr << "Failed to present queue: " << queuepresentresult << std::endl;
        return FrameResult::FAILED;
    }
    framenumber++;
    return FrameResult::SUCCESS;
}

void LodosRenderer::cleanup() {
    deletionqueue.flush();
}

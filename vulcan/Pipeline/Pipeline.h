#pragma once

#include <vulkan/vulkan.h>

class PipelineCreate {
public:
    static void Create(VkDevice device, VkFormat colorFormat, VkPipeline& outPipeline);
    static void Destroy(VkDevice device, VkPipeline& pipeline);
    static VkPipelineLayout GetLayout();
};

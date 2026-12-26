#pragma once
#include <vulkan/vulkan.h>

class ShadowPipeline {
public:
    static void Create(VkDevice device, VkPipeline& outPipeline);
    static void Destroy(VkDevice device, VkPipeline& pipeline);
};

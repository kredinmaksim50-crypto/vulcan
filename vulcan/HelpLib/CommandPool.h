#pragma once

#include <vulkan/vulkan.h>
#include <stdexcept>

struct CommandPoolInfo {
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queueFamilyIndex = 0;
    VkCommandPoolCreateFlags flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
};

struct CommandBufferInfo {
    VkDevice device = VK_NULL_HANDLE;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
};

class CommandPoolUtils {
public:
    static void CreatePool(const CommandPoolInfo& config, VkCommandPool& outCommandPool) {
        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = config.flags;
        poolInfo.queueFamilyIndex = config.queueFamilyIndex;

        if (vkCreateCommandPool(config.device, &poolInfo, nullptr, &outCommandPool) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create VkCommandPool!");
        }
    }

    static void DestroyPool(VkDevice device, VkCommandPool& commandPool) {
        if (commandPool != VK_NULL_HANDLE) {
            vkDestroyCommandPool(device, commandPool, nullptr);
            commandPool = VK_NULL_HANDLE;
        }
    }

    static void CreateBuffer(const CommandBufferInfo& config, VkCommandBuffer& outCommandBuffer) {
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = config.commandPool;
        allocInfo.level = config.level;
        allocInfo.commandBufferCount = 1;

        if (vkAllocateCommandBuffers(config.device, &allocInfo, &outCommandBuffer) != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate VkCommandBuffer!");
        }
    }

    static void DestroyBuffer(VkDevice device, VkCommandPool commandPool, VkCommandBuffer& commandBuffer) {
        if (commandBuffer != VK_NULL_HANDLE) {
            vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
            commandBuffer = VK_NULL_HANDLE;
        }
    }
};

#pragma once
#include <vulkan/vulkan.h>
#include <vector>

struct VulkanSwapchain {
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;

    std::vector<VkImage> images;
    std::vector<VkImageView> imageViews;

    VkFormat imageFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D extent = { 0, 0 };
};

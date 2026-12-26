#pragma once
#include "../../VulkanContext.h"
#include "SwapchainInfo.h"

struct GLFWwindow;

class CreateSwapchain {
public:
    static bool Create(const VulkanContext& ctx, VulkanSwapchain& swapchain, GLFWwindow* window);
    static void Destroy(const VulkanContext& ctx, VulkanSwapchain& swapchain);
};

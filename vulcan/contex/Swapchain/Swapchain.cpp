#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include "Swapchain.h"
#include <algorithm>

bool CreateSwapchain::Create(const VulkanContext& ctx, VulkanSwapchain& swapchain, GLFWwindow* window) {
    // 1. Запрашиваем возможности поверхности (мин/макс картинок и размеры)
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ctx.physicalDevice, ctx.surface, &capabilities);

    // 2. Выбираем формат пикселей (ищем B8G8R8A8_SRGB или берем первый доступный)
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physicalDevice, ctx.surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physicalDevice, ctx.surface, &formatCount, formats.data());

    VkSurfaceFormatKHR chosenFormat = formats[0];
    for (const auto& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosenFormat = format;
            break;
        }
    }
    swapchain.imageFormat = chosenFormat.format;

    // 3. Определяем разрешение (Extent) в пикселях через GLFW
    if (capabilities.currentExtent.width != UINT32_MAX) {
        swapchain.extent = capabilities.currentExtent;
    }
    else {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        swapchain.extent.width = std::clamp(static_cast<uint32_t>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        swapchain.extent.height = std::clamp(static_cast<uint32_t>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }

    // 4. Выбираем количество картинок (обычно min + 1, чтобы не ждать драйвер)
    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    // 5. Создаем сам VkSwapchainKHR
    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = ctx.surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = chosenFormat.format;
    createInfo.imageColorSpace = chosenFormat.colorSpace;
    createInfo.imageExtent = swapchain.extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform = capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR; // Гарантированно поддерживается везде (V-Sync)
    createInfo.clipped = VK_TRUE;

    if (vkCreateSwapchainKHR(ctx.device, &createInfo, nullptr, &swapchain.swapchain) != VK_SUCCESS) {
        return false;
    }

    // 6. Получаем массив VkImage из созданного Swapchain
    vkGetSwapchainImagesKHR(ctx.device, swapchain.swapchain, &imageCount, nullptr);
    swapchain.images.resize(imageCount);
    vkGetSwapchainImagesKHR(ctx.device, swapchain.swapchain, &imageCount, swapchain.images.data());

    // 7. Создаем VkImageView для каждой картинки
    swapchain.imageViews.resize(imageCount);
    for (size_t i = 0; i < imageCount; i++) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = swapchain.images[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = swapchain.imageFormat;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(ctx.device, &viewInfo, nullptr, &swapchain.imageViews[i]) != VK_SUCCESS) {
            return false;
        }
    }

    return true;
}

void CreateSwapchain::Destroy(const VulkanContext& ctx, VulkanSwapchain& swapchain) {
    // Сначала удаляем все ImageView
    for (auto imageView : swapchain.imageViews) {
        if (imageView != VK_NULL_HANDLE) {
            vkDestroyImageView(ctx.device, imageView, nullptr);
        }
    }
    swapchain.imageViews.clear();
    swapchain.images.clear(); // Сами VkImage удаляются драйвером при уничтожении swapchain

    // Затем уничтожаем сам Swapchain
    if (swapchain.swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(ctx.device, swapchain.swapchain, nullptr);
        swapchain.swapchain = VK_NULL_HANDLE;
    }

    swapchain.imageFormat = VK_FORMAT_UNDEFINED;
    swapchain.extent = { 0, 0 };
}

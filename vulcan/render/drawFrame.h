#pragma once
#include<vulkan/vulkan.h>
#include"../../main.h"
#include "../../MainCreateResurses.h"
#include "UI.h"
#include "BeginComandBuffer.h"

inline void recreateSwapchain(const VulkanContext& ctx, VulkanSwapchain& swapchain, GLFWwindow* window)
{
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(window, &width, &height);
        glfwWaitEvents();
    }

    vkDeviceWaitIdle(ctx.device);

    CreateSwapchain::Destroy(ctx, swapchain);
    // 1. Уничтожаем старый буфер глубины
    {
        int width = 0, height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        while (width == 0 || height == 0) {
            glfwGetFramebufferSize(window, &width, &height);
            glfwWaitEvents();
        }
        vkDeviceWaitIdle(ctx.device);
        {
            if (depthImageView != VK_NULL_HANDLE) {
                vkDestroyImageView(ctx.device, depthImageView, nullptr);
                depthImageView = VK_NULL_HANDLE;
            }
            if (depthImage != VK_NULL_HANDLE) {
                vkDestroyImage(ctx.device, depthImage, nullptr);
                depthImage = VK_NULL_HANDLE;
            }
            if (depthImageMemory != VK_NULL_HANDLE) {
                vkFreeMemory(ctx.device, depthImageMemory, nullptr);
                depthImageMemory = VK_NULL_HANDLE;
            }
        }

    }


    CreateSwapchain::Create(ctx, swapchain, window);

    //создаем буфер глубины
    {
        const VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;

        ImageCreateConfig depthImgConfig{};
        depthImgConfig.physicalDevice = ctx.physicalDevice;
        depthImgConfig.device = ctx.device;
        depthImgConfig.width = swapchain.extent.width;   // или ваше поле размера в swapchain
        depthImgConfig.height = swapchain.extent.height;
        depthImgConfig.format = depthFormat;
        depthImgConfig.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;

        createImage(depthImgConfig, depthImage, depthImageMemory);

        ImageViewCreateConfig depthViewConfig{};
        depthViewConfig.device = ctx.device;
        depthViewConfig.image = depthImage;
        depthViewConfig.format = depthFormat;
        depthViewConfig.aspectFlags = VK_IMAGE_ASPECT_DEPTH_BIT;

        depthImageView = createImageView(depthViewConfig);
    }
}



inline bool  drawFrame(
    const VulkanContext& ctx,
    VulkanSwapchain& swapchain,
    GLFWwindow* window,
    VkCommandBuffer commandBuffer,
    VkSemaphore imageAvailableSemaphore,
    VkSemaphore* renderFinishedSemaphores,
    VkFence currentInFlightFence
) {
    vkWaitForFences(ctx.device, 1, &currentInFlightFence, VK_TRUE, UINT64_MAX);

    if (ImageViews == VK_NULL_HANDLE) throw std::runtime_error("outImage is NULL!");
    if (ImageViewss == VK_NULL_HANDLE) throw std::runtime_error("ImageView is NULL!");
    if (shadowPipeline == VK_NULL_HANDLE) throw std::runtime_error("shadowPipeline is NULL!");
    if (shadowDescriptorSet == VK_NULL_HANDLE) throw std::runtime_error("shadowDescriptorSet is NULL!");
    if (shadowUboMapped == nullptr) throw std::runtime_error("shadowUboMapped is NULL!");

    uint32_t imageIndex = 0;
    VkResult result = vkAcquireNextImageKHR(
        ctx.device,
        swapchain.swapchain,
        UINT64_MAX,
        imageAvailableSemaphore,
        VK_NULL_HANDLE,
        &imageIndex
    );

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain(ctx, swapchain, window);
        return false;
    }

    // Берем семафор, привязанный к конкретной картинке swapchain
    VkSemaphore currentRenderFinished = renderFinishedSemaphores[imageIndex];

    vkResetFences(ctx.device, 1, &currentInFlightFence);
    vkResetCommandBuffer(commandBuffer, 0);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    // Убедись, что RecordCommandBuffer записывает именно в переданный commandBuffer!
    RecordCommandBuffer(beginInfo, commandBuffer, imageIndex);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &imageAvailableSemaphore;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &currentRenderFinished; // <-- Используем [imageIndex]

    vkQueueSubmit(ctx.graphicsQueue, 1, &submitInfo, currentInFlightFence);

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &currentRenderFinished; // <-- Используем [imageIndex]
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain.swapchain;
    presentInfo.pImageIndices = &imageIndex;

    result = vkQueuePresentKHR(ctx.graphicsQueue, &presentInfo);



    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        recreateSwapchain(ctx, swapchain, window);
    }

    return true;
}


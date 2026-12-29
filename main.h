#pragma once

#include <windows.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vulkan/vulkan.h>
#include <vector>

#include "vulcan/scene/Camera.h"
#include "vulcan/VulkanContext.h"
#include "vulcan/contex/VulkanContextInit/createContext.h"
#include "vulcan/contex/Swapchain/SwapchainInfo.h"
#include "vulcan/contex/Swapchain/Swapchain.h"
#include "vulcan/contex/Window/Window.h"
#include "vulcan/contex/Window/WindowCreate.h"
#include "vulcan/HelpLib/CommandPool.h"
#include "vulcan/Pipeline/Pipeline.h"
#include "vulcan/HelpLib/VulkanImageUtils.h"
#include "vulcan/HelpLib/Dear_UI/imgui.h"
#include "vulcan/HelpLib/Dear_UI/backends/imgui_impl_glfw.h"
#include "vulcan/HelpLib/Dear_UI/backends/imgui_impl_vulkan.h"

#include <commdlg.h>
#include <string>
#include "vulcan/Pipeline/ShadowPipeline.h"



inline    uint32_t currentFrame = 1;


inline Camera camera{};

inline VkPipeline graphicsPipeline = VK_NULL_HANDLE;

inline Window window{};
inline VulkanContext ctx{};
inline VulkanSwapchain swapchain{};

inline VkCommandPool commandPool = VK_NULL_HANDLE;
inline VkCommandBuffer commandBuffer[2] = { VK_NULL_HANDLE };

constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;
constexpr uint32_t MAX_SWAPCHAIN_IMAGES = 8;

inline VkSemaphore imageAvailableSemaphore[MAX_FRAMES_IN_FLIGHT] = { VK_NULL_HANDLE };
inline VkFence inFlightFence[MAX_FRAMES_IN_FLIGHT] = { VK_NULL_HANDLE };
inline VkSemaphore renderFinishedSemaphore[MAX_SWAPCHAIN_IMAGES] = { VK_NULL_HANDLE };

inline ImageCreateConfig ImageCreateConfigs{};
inline ImageViewCreateConfig ImageViewCreateConfigs{};
inline VkImage depthImage = VK_NULL_HANDLE;
inline VkDeviceMemory depthImageMemory = VK_NULL_HANDLE;
inline VkImageView depthImageView = VK_NULL_HANDLE;

inline VkDescriptorPool descriptorPool = VK_NULL_HANDLE;


inline VkDescriptorSetLayout textureSetLayout = VK_NULL_HANDLE;
inline TextureData whiteDummyTexture{};
inline TextureData normalDummyTexture{};
inline VkBuffer defaultMaterialUboBuffer = VK_NULL_HANDLE;       // Сам буфер (передаётся в VkDescriptorBufferInfo)
inline VkDeviceMemory defaultMaterialUboMemory = VK_NULL_HANDLE; // Его видеопамять (нужна для очистки при закрытии)

inline VkDescriptorSet defaultWhiteDescriptor = VK_NULL_HANDLE;


inline int selectModels = 0;



inline VkPipeline shadowPipeline;

inline VkDescriptorSetLayout shadowSetLayout = VK_NULL_HANDLE;
inline VkDescriptorSet shadowDescriptorSet = VK_NULL_HANDLE;

inline void* shadowUboMapped = nullptr;
inline VkDeviceMemory shadowUboMemory = VK_NULL_HANDLE;

inline VkDeviceMemory shadowImageMemory = VK_NULL_HANDLE;
inline VkBuffer shadowUboBuffer = VK_NULL_HANDLE;


inline VkImageView ImageViewss;
inline VkImage ImageViews;
inline VkSampler samplers;
inline VkSampler samplers2;
inline VkImageView cascadeImageViews[3];



#include "vulcan/scene/models/Scene.h"

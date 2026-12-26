#define GLFW_INCLUDE_VULKAN
#include "../VulkanContextInit/createContext.h"
#include <GLFW/glfw3.h>
#include <vector>
#include "../../VulkanContext.h"

bool CreateContext::Create(VulkanContext& object, GLFWwindow* window) {
    // 1. Создание VkInstance
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.apiVersion = VK_API_VERSION_1_3;

    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    const char* validationLayers[] = {
"VK_LAYER_KHRONOS_validation"
    };


    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = glfwExtensionCount;
    createInfo.ppEnabledExtensionNames = glfwExtensions;
    createInfo.enabledLayerCount = 1;                  // <-- Добавили
    createInfo.ppEnabledLayerNames = validationLayers;


    if (vkCreateInstance(&createInfo, nullptr, &object.instance) != VK_SUCCESS) {
        return false;
    }

    // 2. Создание VkSurfaceKHR
    if (glfwCreateWindowSurface(object.instance, window, nullptr, &object.surface) != VK_SUCCESS) {
        return false;
    }

    // 3. Выбор VkPhysicalDevice и поиск графической очереди
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(object.instance, &deviceCount, nullptr);
    if (deviceCount == 0) return false;

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(object.instance, &deviceCount, devices.data());

    for (const auto& device : devices) {
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

        for (uint32_t i = 0; i < queueFamilyCount; i++) {
            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, object.surface, &presentSupport);

            if ((queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && presentSupport) {
                object.physicalDevice = device;
                object.graphicsQueueFamily = i;
                break;
            }
        }
        if (object.physicalDevice != VK_NULL_HANDLE) break;
    }

    if (object.physicalDevice == VK_NULL_HANDLE) return false;

    // 4. Создание VkDevice и получение VkQueue
    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = object.graphicsQueueFamily;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;

    const char* deviceExtensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VkPhysicalDeviceVulkan13Features features13{};
    features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features13.dynamicRendering = VK_TRUE;
    features13.synchronization2 = VK_TRUE;

    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.features.samplerAnisotropy = VK_TRUE;
    features2.pNext = &features13;

    VkDeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.queueCreateInfoCount = 1;
    deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
    deviceCreateInfo.enabledExtensionCount = 1;
    deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions;
    deviceCreateInfo.pNext = &features2;
    deviceCreateInfo.pEnabledFeatures = nullptr;

    if (vkCreateDevice(object.physicalDevice, &deviceCreateInfo, nullptr, &object.device) != VK_SUCCESS) {
        return false;
    }

    vkGetDeviceQueue(object.device, object.graphicsQueueFamily, 0, &object.graphicsQueue);
    return true;
}

void CreateContext::Destroy(VulkanContext& ctx) {
    if (ctx.device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(ctx.device); // Ждем, пока видеокарта закончит все задачи
        vkDestroyDevice(ctx.device, nullptr);
        ctx.device = VK_NULL_HANDLE;
    }

    if (ctx.surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(ctx.instance, ctx.surface, nullptr);
        ctx.surface = VK_NULL_HANDLE;
    }

    if (ctx.instance != VK_NULL_HANDLE) {
        vkDestroyInstance(ctx.instance, nullptr);
        ctx.instance = VK_NULL_HANDLE;
    }

    ctx.physicalDevice = VK_NULL_HANDLE;
    ctx.graphicsQueue = VK_NULL_HANDLE;
    ctx.graphicsQueueFamily = UINT32_MAX;
}

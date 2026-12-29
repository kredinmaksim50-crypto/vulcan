#include "main.h"
#include <vulkan/vulkan.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "MainCreateResurses.h"            // <-- Перенесли наверх!
#include "vulcan/scene/models/Scene.h"
#include "vulcan/scene/models/ModelWork.h"
#include "vulcan/render/drawFrame.h"

#include <windows.h>
#include <commdlg.h>
#include <string>

#include "vulcan/scene/models/LoadModel.h"



#include <cstdlib>
int main() {



    {
        WindowCreate::Create(window);
        CreateContext::Create(ctx, window.handle);
        CreateSwapchain::Create(ctx, swapchain, window.handle);
    }

    {
        constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;
        VkCommandBuffer commandBuffers[MAX_FRAMES_IN_FLIGHT] = { VK_NULL_HANDLE };

        // 2. В коде создания (оставляем 1 общий commandPool, но выделяем 2 буфера):
        CommandPoolInfo commandPoolInfos{};
        commandPoolInfos.device = ctx.device;
        commandPoolInfos.queueFamilyIndex = ctx.graphicsQueueFamily;
        commandPoolInfos.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        CommandPoolUtils::CreatePool(commandPoolInfos, commandPool);

        CommandBufferInfo commandBufferInfos{};
        commandBufferInfos.device = ctx.device;
        commandBufferInfos.commandPool = commandPool;
        commandBufferInfos.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

        for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            CommandPoolUtils::CreateBuffer(commandBufferInfos, commandBuffer[i]);
        }
    }

    {
        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        // 1. Создаем по числу кадров в полете (MAX_FRAMES_IN_FLIGHT = 2)
        for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            vkCreateSemaphore(ctx.device, &semaphoreInfo, nullptr, &imageAvailableSemaphore[i]);
            vkCreateFence(ctx.device, &fenceInfo, nullptr, &inFlightFence[i]);
        }

        // 2. Создаем по числу реальных картинок в swapchain (обычно 2 или 3)
        for (size_t i = 0; i < swapchain.images.size(); i++) {
            vkCreateSemaphore(ctx.device, &semaphoreInfo, nullptr, &renderFinishedSemaphore[i]);
        }
    }


    if (ctx.device == VK_NULL_HANDLE)
    {
        throw std::runtime_error("Ошибка в drawFrame: VulkanContext не инициализирован!");
    }

    createBufferDepth();
   

    DescriptorSetLayoutBinding();

    PipelineCreate::Create(ctx.device, swapchain.imageFormat, graphicsPipeline);
    ShadowPipeline::Create(ctx.device, shadowPipeline);

    // Создание DescriptorPool и белой текстуры-заглушки
    createPoolAndTecxture();


    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();

        ImGui_ImplGlfw_InitForVulkan(window.handle, true);

        ImGui_ImplVulkan_InitInfo initInfo{};
        initInfo.Instance = ctx.instance;
        initInfo.PhysicalDevice = ctx.physicalDevice;
        initInfo.Device = ctx.device;
        initInfo.QueueFamily = ctx.graphicsQueueFamily;
        initInfo.Queue = ctx.graphicsQueue;
        initInfo.DescriptorPool = descriptorPool;
        initInfo.MinImageCount = 2;
        initInfo.ImageCount = 4;

        initInfo.UseDynamicRendering = true;
        initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &swapchain.imageFormat;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;

        ImGui_ImplVulkan_Init(&initInfo);
    }

    createBufferForShadow(ctx);
    

    Scene scenes;
    
    scene = scenes;
    
    scene.inits(ctx.device, ctx.physicalDevice);

    glm::vec3 a = glm::vec3(100.0f, 100.0f, 100.0f);
    

    //create models
    {
        PBRMaterialInput testFloor{};
        // Если текстур пока нет — оставь пути пустыми "", подставятся твои заглушки:
        testFloor.albedoPath = "";
        testFloor.normalPath = "";
        testFloor.metallicRoughnessPath = "";
        testFloor.aoPath = "";

        // Настраиваем физические свойства поверхности:
        testFloor.baseColorFactor = glm::vec4(0.0f, 0.45f, 0.45f, 1.0f);
        testFloor.metallicFactor = 0.0f;  // 
        testFloor.roughnessFactor = 0.5f; // Гладкая поверхность, чтобы чётко видеть блик от солнца
        testFloor.aoFactor = 1.0f;

        PBRMaterialInput testFloor2{};
        // Если текстур пока нет — оставь пути пустыми "", подставятся твои заглушки:
        testFloor2.albedoPath = "";
        testFloor2.normalPath = "";
        testFloor2.metallicRoughnessPath = "";
        testFloor2.aoPath = "";

        // Настраиваем физические свойства поверхности:
        testFloor2.baseColorFactor = glm::vec4(1.0f, 1.00f, 0.45f, 1.0f);
        testFloor2.metallicFactor = 0.4f;  // 
        testFloor2.roughnessFactor = 0.5f; // Гладкая поверхность, чтобы чётко видеть блик от солнца
        testFloor2.aoFactor = 1.0f;


        scene.createSphere(0.0f, 0.0f, 0.0f, 1.0f, glm::vec3(1.0f), &testFloor2);

        scene.createCube(0.0f, 0.0f, 5.0f, 1.0f, glm::vec3(1.0f), &testFloor2);

        scene.createPlane(0.0f, -3.0f, 0.0f, 100.0f, glm::vec3(1.0f), &testFloor);



        selectModel(0);
    }
    
        


    float lastFrameTime = static_cast<float>(glfwGetTime());
    currentFrame = 0;
    while (!glfwWindowShouldClose(window.handle)) {



        float currentFrameTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrameTime - lastFrameTime;
        lastFrameTime = currentFrameTime;

        glfwPollEvents();

        if (glfwGetKey(window.handle, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window.handle, GLFW_TRUE);
        }

        CameraController::Update(&camera, window.handle, deltaTime);

       
       bool a = drawFrame(ctx, swapchain, window.handle, commandBuffer[currentFrame], imageAvailableSemaphore[currentFrame],
           renderFinishedSemaphore, inFlightFence[currentFrame]);
       if (a == true)
       {
           currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
       }
       
    }

    vkDeviceWaitIdle(ctx.device);

    scene.cleanup();
    ShadowPipeline::Destroy(ctx.device, shadowPipeline);
    PipelineCreate::Destroy(ctx.device, graphicsPipeline);

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (descriptorPool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(ctx.device, descriptorPool, nullptr);
        descriptorPool = VK_NULL_HANDLE;
    }

    // 1. Удаляем синхронизацию кадров в полете (2 штуки)
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        if (imageAvailableSemaphore[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(ctx.device, imageAvailableSemaphore[i], nullptr);
            imageAvailableSemaphore[i] = VK_NULL_HANDLE;
        }
        if (inFlightFence[i] != VK_NULL_HANDLE) {
            vkDestroyFence(ctx.device, inFlightFence[i], nullptr);
            inFlightFence[i] = VK_NULL_HANDLE;
        }
    }

    // 2. Удаляем семафоры картинок swapchain
    for (uint32_t i = 0; i < MAX_SWAPCHAIN_IMAGES; i++) {
        if (renderFinishedSemaphore[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(ctx.device, renderFinishedSemaphore[i], nullptr);
            renderFinishedSemaphore[i] = VK_NULL_HANDLE;
        }
    }


    // 1. Буфер глубины (Depth Buffer)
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

    // 2. Карта теней (Shadow Map)
    if (samplers != VK_NULL_HANDLE) {
        vkDestroySampler(ctx.device, samplers, nullptr);
        samplers = VK_NULL_HANDLE;
    }

    if (samplers2 != VK_NULL_HANDLE) {
        vkDestroySampler(ctx.device, samplers2, nullptr);
        samplers2 = VK_NULL_HANDLE;
    }

    if (ImageViewss != VK_NULL_HANDLE) {
        vkDestroyImageView(ctx.device, ImageViewss, nullptr);
        ImageViewss = VK_NULL_HANDLE;
    }
    if (ImageViews != VK_NULL_HANDLE) {
        vkDestroyImage(ctx.device, ImageViews, nullptr);
        ImageViews = VK_NULL_HANDLE;
    }
    if (shadowImageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, shadowImageMemory, nullptr);
        shadowImageMemory = VK_NULL_HANDLE;
    }

    // 3. Shadow UBO
    if (shadowUboMemory != VK_NULL_HANDLE) {
        vkUnmapMemory(ctx.device, shadowUboMemory);
    }
    if (shadowUboBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, shadowUboBuffer, nullptr);
        shadowUboBuffer = VK_NULL_HANDLE;
    }
    if (shadowUboMemory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, shadowUboMemory, nullptr);
        shadowUboMemory = VK_NULL_HANDLE;
    }

    // 4. Заглушки PBR-текстур и дефолтный Material UBO
    auto destroyTextureData = [&](TextureData& tex) {
        if (tex.sampler != VK_NULL_HANDLE) { vkDestroySampler(ctx.device, tex.sampler, nullptr); tex.sampler = VK_NULL_HANDLE; }
        if (tex.view != VK_NULL_HANDLE) { vkDestroyImageView(ctx.device, tex.view, nullptr); tex.view = VK_NULL_HANDLE; }
        if (tex.image != VK_NULL_HANDLE) { vkDestroyImage(ctx.device, tex.image, nullptr); tex.image = VK_NULL_HANDLE; }
        if (tex.memory != VK_NULL_HANDLE) { vkFreeMemory(ctx.device, tex.memory, nullptr); tex.memory = VK_NULL_HANDLE; }
        };

    destroyTextureData(whiteDummyTexture);
    destroyTextureData(normalDummyTexture);

    if (defaultMaterialUboBuffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(ctx.device, defaultMaterialUboBuffer, nullptr);
        defaultMaterialUboBuffer = VK_NULL_HANDLE;
    }
    if (defaultMaterialUboMemory != VK_NULL_HANDLE) {
        vkFreeMemory(ctx.device, defaultMaterialUboMemory, nullptr);
        defaultMaterialUboMemory = VK_NULL_HANDLE;
    }




    CommandPoolUtils::DestroyPool(ctx.device, commandPool);

    CreateSwapchain::Destroy(ctx, swapchain);
    CreateContext::Destroy(ctx);
    WindowCreate::Destroy(window);

    return 0;
}

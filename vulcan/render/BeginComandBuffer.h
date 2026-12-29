#pragma once
#include "../../main.h"
#include "UI.h"
#include <vector>
#include <cmath>
#include <algorithm>



glm::mat4 CalculateCascadeMatrix(
    float nearPlane, float farPlane,
    float fovRadians, float aspectRatio,
    const glm::mat4& cameraView,
    const glm::vec3& lightDir,
    float shadowMapResolution,   // должно совпадать с фактическим размером карты (4096)
    float& outRadius)
{
    // 1. Проекция для отрезка (nearPlane -> farPlane)
    glm::mat4 subProj = glm::perspectiveRH_ZO(fovRadians, aspectRatio, nearPlane, farPlane);
    glm::mat4 invCam = glm::inverse(subProj * cameraView);

    // 2. 8 углов фрустума в мировых координатах (Vulkan depth [0,1])
    glm::vec3 corners[8];
    glm::vec3 center(0.0f);
    int idx = 0;
    for (int x = 0; x < 2; ++x)
        for (int y = 0; y < 2; ++y)
            for (int z = 0; z < 2; ++z) {
                glm::vec4 pt = invCam * glm::vec4(2.0f * x - 1.0f, 2.0f * y - 1.0f, float(z), 1.0f);
                corners[idx] = glm::vec3(pt) / pt.w;
                center += corners[idx];
                ++idx;
            }
    center /= 8.0f;

    // 3. Радиус ограничивающей сферы (стабилен при повороте камеры)
    float radius = 0.0f;
    for (int i = 0; i < 8; ++i)
        radius = std::max(radius, glm::length(corners[i] - center));

    radius *= 1.2f;
    radius = std::ceil(radius * 16.0f) / 16.0f;
    outRadius = radius;

    // 4. Texel Snapping
    float worldUnitsPerTexel = (radius * 2.0f) / shadowMapResolution;
    glm::mat4 tempView = glm::lookAt(center + lightDir * radius, center, glm::vec3(0.0f, 1.0f, 0.0f));

    glm::vec4 lightSpaceCenter = tempView * glm::vec4(center, 1.0f);
    lightSpaceCenter.x = std::floor(lightSpaceCenter.x / worldUnitsPerTexel) * worldUnitsPerTexel;
    lightSpaceCenter.y = std::floor(lightSpaceCenter.y / worldUnitsPerTexel) * worldUnitsPerTexel;
    glm::vec3 snappedCenter = glm::vec3(glm::inverse(tempView) * lightSpaceCenter);

    // 5. Финальные матрицы. zExtent = max(radius*10, 150), far = zExtent*2.
    //    ВАЖНО: эта формула зеркалится в шейдере как:
    //      cascadeDepthExtent = max(cascadeRadii[i] * 20.0, 300.0);
    //    Если меняете коэффициенты здесь — синхронно меняйте их в шейдере.
    float zExtent = std::max(radius * 10.0f, 150.0f);
    glm::mat4 lightView = glm::lookAt(snappedCenter + lightDir * zExtent, snappedCenter, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightProj = glm::orthoRH_ZO(-radius, radius, -radius, radius, 0.1f, zExtent * 2.0f);
    lightProj[1][1] *= -1; // Y-flip для Vulkan viewport

    return lightProj * lightView;
}

inline void RecordCommandBuffer(VkCommandBufferBeginInfo& beginInfo, VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    ShadowUBO uboData{};
    {
        static glm::vec3 sunDirection = glm::vec3(0.5f, 1.0f, 0.3f);
        glm::vec3 lightDir = glm::normalize(sunDirection);

        // Сплиты = границы каскадов: [0.1, 8] [8, 26] [26, 100]
        // В UBO уходит vec4(splits[1], splits[2], splits[3], 0) = (8, 26, 100, 0)
        // Шейдер сравнивает: depth > .x → каскад 1, depth > .y → каскад 2, depth >= .z → без тени.
        float splits[4] = { 0.1f, 8.0f, 26.0f, 100.0f };

        // Фактическое разрешение shadow map — 4096.
        float shadowMapResolution = 4096.0f;
        float fovDegrees = 45.0f;

        glm::mat4 cameraView = glm::lookAt(camera.position, camera.position + camera.front, camera.up);
        float aspectRatio = (float)swapchain.extent.width / (float)swapchain.extent.height;

        for (int i = 0; i < 3; ++i) {
            float cascadeRadius = 0.0f;
            uboData.cascadeMatrices[i] = CalculateCascadeMatrix(
                splits[i], splits[i + 1],
                glm::radians(fovDegrees), aspectRatio,
                cameraView, lightDir, shadowMapResolution,
                cascadeRadius
            );
            uboData.cascadeRadii[i] = cascadeRadius;
        }

        uboData.cascadeSplits = glm::vec4(splits[1], splits[2], splits[3], 0.0f);
        uboData.cameraView = cameraView;
        uboData.lightDir = glm::vec4(lightDir, 0.0f);
        uboData.cameraPos = glm::vec4(camera.position, 1.0f);

        memcpy(shadowUboMapped, &uboData, sizeof(uboData));
    }



    // А. Переводим все 3 слоя карты теней в режим записи глубины
    VkImageMemoryBarrier2 shadowToDepth{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
    shadowToDepth.srcStageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
    shadowToDepth.srcAccessMask = 0;
    shadowToDepth.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    shadowToDepth.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadowToDepth.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    shadowToDepth.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowToDepth.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToDepth.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToDepth.image = ImageViews;
    shadowToDepth.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 3 }; // 3 слоя!

    VkDependencyInfo depToDepth{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
    depToDepth.imageMemoryBarrierCount = 1;
    depToDepth.pImageMemoryBarriers = &shadowToDepth;
    vkCmdPipelineBarrier2(commandBuffer, &depToDepth);

    // Б и В. Рендерим сцену 3 раза — по разу в каждый слой каскада (2048x2048)
    for (int i = 0; i < 3; ++i) {
        VkRenderingAttachmentInfo shadowDepthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        shadowDepthAttachment.imageView = cascadeImageViews[i]; // Рендерим в i-й слой
        shadowDepthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        shadowDepthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        shadowDepthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        shadowDepthAttachment.clearValue.depthStencil = { 1.0f, 0 };

        VkRenderingInfo shadowRenderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
        shadowRenderingInfo.renderArea = { { 0, 0 },{ 4096, 4096 } };
        shadowRenderingInfo.layerCount = 1;
        shadowRenderingInfo.colorAttachmentCount = 0;
        shadowRenderingInfo.pDepthAttachment = &shadowDepthAttachment;

        vkCmdBeginRendering(commandBuffer, &shadowRenderingInfo);
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shadowPipeline);

        VkViewport shadowViewport{ 0.0f, 0.0f, 4096.0f, 4096.0f, 0.0f, 1.0f };
        vkCmdSetViewport(commandBuffer, 0, 1, &shadowViewport);

        VkRect2D shadowScissor{ { 0, 0 },{ 4096, 4096 } };
        vkCmdSetScissor(commandBuffer, 0, 1, &shadowScissor);

        scene.renderAll(commandBuffer, PipelineCreate::GetLayout(), uboData.cascadeMatrices[i]);
        vkCmdEndRendering(commandBuffer);
    }

    // Г. Переводим все 3 слоя карты теней в режим чтения для основного шейдера
    VkImageMemoryBarrier2 shadowToRead{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
    shadowToRead.srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    shadowToRead.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadowToRead.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    shadowToRead.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
    shadowToRead.oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowToRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    shadowToRead.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToRead.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadowToRead.image = ImageViews;
    shadowToRead.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 3 }; // 3 слоя!

    VkDependencyInfo depToRead{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
    depToRead.imageMemoryBarrierCount = 1;
    depToRead.pImageMemoryBarriers = &shadowToRead;
    vkCmdPipelineBarrier2(commandBuffer, &depToRead);

    VkImageMemoryBarrier2 imageBarriers[2]{};
    {
        imageBarriers[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        imageBarriers[0].srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        imageBarriers[0].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        imageBarriers[0].dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        imageBarriers[0].dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        imageBarriers[0].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageBarriers[0].newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        imageBarriers[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imageBarriers[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imageBarriers[0].image = depthImage;
        imageBarriers[0].subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 };

        imageBarriers[1].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        imageBarriers[1].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        imageBarriers[1].srcAccessMask = 0;
        imageBarriers[1].dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        imageBarriers[1].dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        imageBarriers[1].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageBarriers[1].newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        imageBarriers[1].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imageBarriers[1].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imageBarriers[1].image = swapchain.images[imageIndex];
        imageBarriers[1].subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    }

    VkDependencyInfo dependencyInfo{};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 2;
    dependencyInfo.pImageMemoryBarriers = imageBarriers;

    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);

    VkRenderingAttachmentInfo colorAttachment{};
    VkRenderingAttachmentInfo depthAttachment{};
    VkRenderingInfo renderingInfo{};

    {
            colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colorAttachment.imageView = swapchain.imageViews[imageIndex];
        colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue.color = { { 0.0f, 0.0f, 0.0f, 1.0f } };
        depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depthAttachment.imageView = depthImageView;
        depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.clearValue.depthStencil = { 1.0f, 0 };
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea = { { 0, 0 }, swapchain.extent };
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;
        renderingInfo.pDepthAttachment = &depthAttachment;
    }
    // 3. Запуск рендеринга и настройка состояния
    vkCmdBeginRendering(commandBuffer, &renderingInfo);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);
    vkCmdBindDescriptorSets(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        PipelineCreate::GetLayout(),
        1,
        1,
        &shadowDescriptorSet,
        0,
        nullptr
    );
    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(swapchain.extent.width);
    viewport.height = static_cast<float>(swapchain.extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = swapchain.extent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
    float aspectRatio = static_cast<float>(swapchain.extent.width) / static_cast<float>(swapchain.extent.height);
    glm::mat4 viewProj = CameraController::GetViewProjection(&camera, aspectRatio);
    scene.renderAll(commandBuffer, PipelineCreate::GetLayout(), viewProj);
    UiUpdate();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
    vkCmdEndRendering(commandBuffer);
    VkImageMemoryBarrier toPresentBarrier{};
    {
        toPresentBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toPresentBarrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        toPresentBarrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        toPresentBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresentBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresentBarrier.image = swapchain.images[imageIndex];
        toPresentBarrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        toPresentBarrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        toPresentBarrier.dstAccessMask = 0;
    }
    vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        0, 0, nullptr, 0, nullptr, 1, &toPresentBarrier);
    vkEndCommandBuffer(commandBuffer);
}
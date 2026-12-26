#pragma once
#include "../../main.h"
#include "UI.h"
#include <vector>

inline void RecordCommandBuffer(VkCommandBufferBeginInfo &beginInfo, VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    //начинаем командный буфер
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    glm::mat4 lightSpaceMatrix;
    {
        // Направление ОТ поверхности К солнцу (светит сверху-сбоку)
        static glm::vec3 sunDirection = glm::vec3(0.5f, 1.0f, 0.3f);
        glm::vec3 lightDir = glm::normalize(sunDirection);

        // 1. Берем координаты X и Z твоей камеры (Y оставляем 0.0f, чтобы коробка не прыгала по высоте при взлете)
        glm::vec3 shadowCenter = glm::vec3(camera.position.x, 0.0f, camera.position.z);

        // 2. Сдвигаем позицию виртуальной камеры солнца относительно этого центра
        glm::vec3 lightPos = shadowCenter + (lightDir * 50.0f);

        // 3. Заставляем солнце смотреть строго в shadowCenter
        glm::mat4 lightView = glm::lookAt(lightPos, shadowCenter, glm::vec3(0.0f, 1.0f, 0.0f));

        // 4. Ортографическая коробка теперь строится вокруг shadowCenter (20x20 вокруг камеры)
        float shadowRadius = 50.0f;
        glm::mat4 lightProj = glm::orthoRH_ZO(-shadowRadius, shadowRadius, -shadowRadius, shadowRadius, 1.0f, 100.0f);
        lightProj[1][1] *= -1; // Инверсия оси Y для Vulkan

        lightSpaceMatrix = lightProj * lightView;

        // Копируем свежие данные солнца в наш Uniform Buffer
        ShadowUBO uboData{};
        uboData.lightSpaceMatrix = lightSpaceMatrix;
        uboData.lightDir = glm::vec4(lightDir, 0.0f);
        uboData.cameraPos = glm::vec4(camera.position, 1.0f);
        memcpy(shadowUboMapped, &uboData, sizeof(uboData));
    }



    // А. Переводим карту теней в режим записи глубины
    VkImageMemoryBarrier2 shadowToDepth{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
    shadowToDepth.srcStageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
    shadowToDepth.srcAccessMask = 0;
    shadowToDepth.dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    shadowToDepth.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadowToDepth.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    shadowToDepth.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowToDepth.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; // <-- ЭТО ОБЯЗАТЕЛЬНО
    shadowToDepth.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; // <-- ЭТО ОБЯЗАТЕЛЬНО
    shadowToDepth.image = ImageViews;
    shadowToDepth.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 };

    VkDependencyInfo depToDepth{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
    depToDepth.imageMemoryBarrierCount = 1;
    depToDepth.pImageMemoryBarriers = &shadowToDepth;
    vkCmdPipelineBarrier2(commandBuffer, &depToDepth);

    // Б. Настраиваем рендер-пасс только для глубины (2048x2048)
    VkRenderingAttachmentInfo shadowDepthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    shadowDepthAttachment.imageView = ImageViewss; // Ваш VkImageView карты теней
    shadowDepthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowDepthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    shadowDepthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    shadowDepthAttachment.clearValue.depthStencil = { 1.0f, 0 };

    VkRenderingInfo shadowRenderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
    shadowRenderingInfo.renderArea = { {0, 0}, {4096, 4096} };
    shadowRenderingInfo.layerCount = 1;
    shadowRenderingInfo.colorAttachmentCount = 0;
    shadowRenderingInfo.pDepthAttachment = &shadowDepthAttachment;

    // В. Рендерим сцену глазами солнца
    vkCmdBeginRendering(commandBuffer, &shadowRenderingInfo);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shadowPipeline);

    VkViewport shadowViewport{ 0.0f, 0.0f, 4096.0f, 4096.0f, 0.0f, 1.0f };
    vkCmdSetViewport(commandBuffer, 0, 1, &shadowViewport);

    VkRect2D shadowScissor{ {0, 0}, {4096, 4096} };
    vkCmdSetScissor(commandBuffer, 0, 1, &shadowScissor);

    scene.renderAll(commandBuffer, PipelineCreate::GetLayout(), lightSpaceMatrix);
    vkCmdEndRendering(commandBuffer);

    // Г. Переводим карту теней в режим чтения для основного шейдера
    VkImageMemoryBarrier2 shadowToRead{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
    shadowToRead.srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    shadowToRead.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadowToRead.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    shadowToRead.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
    shadowToRead.oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadowToRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    shadowToRead.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; // <-- ЭТО ОБЯЗАТЕЛЬНО
    shadowToRead.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; // <-- ЭТО ОБЯЗАТЕЛЬНО
    shadowToRead.image = ImageViews;
    shadowToRead.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 };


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

    //creste colorAttachment, depthAttachment, renderingInfo
    {
        colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colorAttachment.imageView = swapchain.imageViews[imageIndex];
        colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };


        depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depthAttachment.imageView = depthImageView;
        depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.clearValue.depthStencil = { 1.0f, 0 };


        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea = { {0, 0}, swapchain.extent };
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
    // ==========================================================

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
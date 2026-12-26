#include "../../../../main.h"
#include "HelperModel2Level.h"



using UBO = PBRMaterialUBO;


uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(ctx.physicalDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProps.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    throw std::runtime_error("Не найден тип памяти!");
}

void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props, VkBuffer& buf, VkDeviceMemory& mem) {
    VkBufferCreateInfo info{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(ctx.device, &info, nullptr, &buf);

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(ctx.device, buf, &req);

    VkMemoryAllocateInfo alloc{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
    vkAllocateMemory(ctx.device, &alloc, nullptr, &mem);
    vkBindBufferMemory(ctx.device, buf, mem, 0);
}




void setupPBRMaterial(SceneObject* obj, const PBRMaterialInput* pbrInput)
{
    if (obj == nullptr) return;

    if (pbrInput == nullptr) {
        obj->textureDescriptor = defaultWhiteDescriptor;
    }
    else
    {
        // 1. Грузим 4 карты (обращаемся к obj через ->)
        obj->texture = LoadTextureFromFile(pbrInput->albedoPath, VK_FORMAT_R8G8B8A8_SRGB);
        obj->normalTexture = LoadTextureFromFile(pbrInput->normalPath, VK_FORMAT_R8G8B8A8_UNORM);
        obj->mrTexture = LoadTextureFromFile(pbrInput->metallicRoughnessPath, VK_FORMAT_R8G8B8A8_UNORM);
        obj->aoTexture = LoadTextureFromFile(pbrInput->aoPath, VK_FORMAT_R8G8B8A8_UNORM);

        // 2. Создаём персональный UBO
        UBO uboData{};
        uboData.baseColorFactor = pbrInput->baseColorFactor;
        uboData.metallicFactor = pbrInput->metallicFactor;
        uboData.roughnessFactor = pbrInput->roughnessFactor;
        uboData.aoFactor = pbrInput->aoFactor;

        createBuffer(sizeof(UBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            obj->materialBuffer, obj->materialMemory);

        void* uboPtr = nullptr;
        vkMapMemory(ctx.device, obj->materialMemory, 0, sizeof(UBO), 0, &uboPtr);
        std::memcpy(uboPtr, &uboData, sizeof(UBO));
        vkUnmapMemory(ctx.device, obj->materialMemory);

        // 3. Выделяем дескрипторный сет
        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = descriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &textureSetLayout;

        if (vkAllocateDescriptorSets(ctx.device, &allocInfo, &obj->textureDescriptor) != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate PBR descriptor set!");
        }

        // 4. Выбираем текстуру или заглушку
        auto pickTex = [](const TextureData& tex, const TextureData& fallback) -> const TextureData& {
            return (tex.view != VK_NULL_HANDLE) ? tex : fallback;
            };

        const TextureData& finalAlbedo = pickTex(obj->texture, whiteDummyTexture);
        const TextureData& finalNormal = pickTex(obj->normalTexture, normalDummyTexture);
        const TextureData& finalMR = pickTex(obj->mrTexture, whiteDummyTexture);
        const TextureData& finalAO = pickTex(obj->aoTexture, whiteDummyTexture);

        std::array<VkDescriptorImageInfo, 4> imageInfos{};
        imageInfos[0] = { finalAlbedo.sampler, finalAlbedo.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        imageInfos[1] = { finalNormal.sampler, finalNormal.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        imageInfos[2] = { finalMR.sampler,     finalMR.view,     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        imageInfos[3] = { finalAO.sampler,     finalAO.view,     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };

        VkDescriptorBufferInfo bufferInfo{};
        bufferInfo.buffer = obj->materialBuffer;
        bufferInfo.offset = 0;
        bufferInfo.range = sizeof(UBO);

        std::array<VkWriteDescriptorSet, 5> descriptorWrites{};
        for (uint32_t i = 0; i < 4; i++) {
            descriptorWrites[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptorWrites[i].dstSet = obj->textureDescriptor;
            descriptorWrites[i].dstBinding = i;
            descriptorWrites[i].dstArrayElement = 0;
            descriptorWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            descriptorWrites[i].descriptorCount = 1;
            descriptorWrites[i].pImageInfo = &imageInfos[i];
        }

        descriptorWrites[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrites[4].dstSet = obj->textureDescriptor;
        descriptorWrites[4].dstBinding = 4;
        descriptorWrites[4].dstArrayElement = 0;
        descriptorWrites[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrites[4].descriptorCount = 1;
        descriptorWrites[4].pBufferInfo = &bufferInfo;

        vkUpdateDescriptorSets(ctx.device, static_cast<uint32_t>(descriptorWrites.size()), descriptorWrites.data(), 0, nullptr);
    }
}


void sendVertexAndIndexToGPU(SceneObject* obj, const MeshData& mesh) {
    if (obj == nullptr) return;

    obj->indexCount = static_cast<uint32_t>(mesh.indices.size());

    // 1. Vertex Buffer
    VkDeviceSize vSize = sizeof(Vertex) * mesh.vertices.size();
    createBuffer(vSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        obj->vertexBuffer, obj->vertexMemory);

    void* data = nullptr;
    vkMapMemory(ctx.device, obj->vertexMemory, 0, vSize, 0, &data);
    std::memcpy(data, mesh.vertices.data(), static_cast<size_t>(vSize));
    vkUnmapMemory(ctx.device, obj->vertexMemory);

    // 2. Index Buffer
    VkDeviceSize iSize = sizeof(uint32_t) * mesh.indices.size();
    createBuffer(iSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        obj->indexBuffer, obj->indexMemory);

    vkMapMemory(ctx.device, obj->indexMemory, 0, iSize, 0, &data);
    std::memcpy(data, mesh.indices.data(), static_cast<size_t>(iSize));
    vkUnmapMemory(ctx.device, obj->indexMemory);
}




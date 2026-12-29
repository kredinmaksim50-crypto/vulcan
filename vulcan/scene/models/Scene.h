#pragma once

#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>
#include <cstring>
#include <string>
#include "LoadModel.h"


struct PBRMaterialUBO;
extern VkDescriptorPool descriptorPool;
extern VkDescriptorSetLayout textureSetLayout;
extern VkDescriptorSet defaultWhiteDescriptor;

#include "stb_image.h"



struct MeshPushConstants {
    glm::mat4 viewProj{ 1.0f };
    glm::mat4 model{ 1.0f };
};



struct SceneObject {
    int index = -1;

    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexMemory = VK_NULL_HANDLE;

    VkBuffer indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory indexMemory = VK_NULL_HANDLE;
    uint32_t indexCount = 0;

    TextureData texture{};
    VkDescriptorSet textureDescriptor = VK_NULL_HANDLE;

    glm::vec3 position{ 0.0f };

    glm::mat4 getModelMatrix() const {
        return glm::translate(glm::mat4(1.0f), position);
    }

    TextureData normalTexture{};
    TextureData mrTexture{};
    TextureData aoTexture{};
    VkBuffer materialBuffer = VK_NULL_HANDLE;
    VkDeviceMemory materialMemory = VK_NULL_HANDLE;
};

#include "HelperModel2Level/HelperModel2Level.h"
class Scene {
public:
    std::vector<SceneObject> objects;

    void inits(VkDevice dev, VkPhysicalDevice physDev) {
        device = dev;
        physicalDevice = physDev;
    }
 
    int index = -1;

    // Простое создание куба в координатах (x, y, z)
    template<typename Tss = PBRMaterialInput, typename UBO = PBRMaterialUBO>
    void createCube(float x, float y, float z,
        float size = 1.0f,
        const glm::vec3& color = glm::vec3(1.0f),
        const Tss* pbrInput = nullptr
        ) {
        MeshData mesh = GenerateCubeMesh(size, color);

        SceneObject obj{};
        obj.position = glm::vec3(x, y, z);
        obj.indexCount = static_cast<uint32_t>(mesh.indices.size());
        obj.textureDescriptor = defaultWhiteDescriptor;


        setupPBRMaterial(&obj, pbrInput);
        sendVertexAndIndexToGPU(&obj, mesh);

        
        index += 1;
        obj.index = index;
        objects.push_back(obj);
    }


    template<typename Ts = PBRMaterialInput, typename UBO = PBRMaterialUBO>
    void createSphere(float x, float y, float z, float size = 0.5f, const glm::vec3& color = glm::vec3(1.0f), const Ts* pbrInput = nullptr ) {
        MeshData mesh = GenerateSphereMesh(size, color); //MeshData хранит индексы и вершини

        SceneObject obj{}; //хранит файлы вулкана обекта
        obj.position = glm::vec3(x, y, z);
        obj.indexCount = static_cast<uint32_t>(mesh.indices.size());
        obj.textureDescriptor = defaultWhiteDescriptor;

        setupPBRMaterial(&obj, pbrInput);
        sendVertexAndIndexToGPU(&obj, mesh);

        index += 1;
        obj.index = index;
        objects.push_back(obj);
    }

    template<typename T = PBRMaterialInput, typename UBO = PBRMaterialUBO>
    void createPlane(float x, float y, float z, float size = 10.0f, const glm::vec3& color = glm::vec3(0.8f), const T* pbrInput = nullptr)
    {
        MeshData mesh = GeneratePlaneMesh(size, color); // генерация индексов вершин и вершин (на вершине есть нормаль UV позиция цвет)

        SceneObject obj{};
        obj.position = glm::vec3(x, y, z);
        obj.indexCount = static_cast<uint32_t>(mesh.indices.size());

        setupPBRMaterial(&obj, pbrInput);
        sendVertexAndIndexToGPU(&obj, mesh);


        index += 1;
        obj.index = index;
        objects.push_back(obj);
    }

    void createMyModel(std::string FileLocate, float x, float y, float z, float size = 0.5f, const glm::vec3& color = glm::vec3(1.0f)) {


        std::cout << "[0] Reading file once...\n";
        Assimp::Importer importer;
        unsigned int flags = aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_JoinIdenticalVertices;

        std::u8string u8path = std::filesystem::path(FileLocate).u8string();
        std::string utf8Str(reinterpret_cast<const char*>(u8path.data()), u8path.size());
        const aiScene* scene = importer.ReadFile(utf8Str, flags);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
            throw std::runtime_error("Ошибка Assimp: " + std::string(importer.GetErrorString()));
        }

        std::filesystem::path modelDir = std::filesystem::path(FileLocate).parent_path();

        std::cout << "[1] Start mesh\n";
        MeshData mesh = GenerateLoadModelMesh(scene, color);

        std::cout << "[2] Load Albedo\n";
        TextureData Texture = LoadModelTextureData(scene, modelDir, aiTextureType_BASE_COLOR, VK_FORMAT_R8G8B8A8_SRGB);

        std::cout << "[3] Load Normal\n";
        TextureData normalTextures = LoadModelTextureData(scene, modelDir, aiTextureType_NORMALS, VK_FORMAT_R8G8B8A8_UNORM);

        std::cout << "[4] Load MR\n";
        TextureData mrTexture = LoadModelTextureData(scene, modelDir, aiTextureType_METALNESS, VK_FORMAT_R8G8B8A8_UNORM);

        std::cout << "[5] Load AO\n";
        TextureData aoTexture = LoadModelTextureData(scene, modelDir, aiTextureType_AMBIENT_OCCLUSION, VK_FORMAT_R8G8B8A8_UNORM);

        std::cout << "[6] Done\n";


        SceneObject obj{};
        obj.position = glm::vec3(x, y, z);
        obj.indexCount = static_cast<uint32_t>(mesh.indices.size());
        obj.texture = Texture;
        obj.aoTexture = aoTexture;
        obj.normalTexture = normalTextures;
        obj.mrTexture = mrTexture;


        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = descriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &textureSetLayout;

        VkDescriptorImageInfo imageInfos[4]{};

        VkWriteDescriptorSet descriptorWrite[5]{};

        if (vkAllocateDescriptorSets(device, &allocInfo, &obj.textureDescriptor) != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate descriptor set for model!");
        }

        

        // 0: Albedo
        if (Texture.view != VK_NULL_HANDLE) {
            imageInfos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[0].imageView = Texture.view;
            imageInfos[0].sampler = Texture.sampler;
        }
        else {
            imageInfos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[0].imageView = whiteDummyTexture.view;
            imageInfos[0].sampler = whiteDummyTexture.sampler;
        }

        // 1: Normal Map
        if (normalTextures.view != VK_NULL_HANDLE) {
            imageInfos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[1].imageView = normalTextures.view;
            imageInfos[1].sampler = normalTextures.sampler;
        }
        else {
            imageInfos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[1].imageView = normalDummyTexture.view;
            imageInfos[1].sampler = normalDummyTexture.sampler;
        }

        // 2: Metallic-Roughness
        if (mrTexture.view != VK_NULL_HANDLE) {
            imageInfos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[2].imageView = mrTexture.view;
            imageInfos[2].sampler = mrTexture.sampler;
        }
        else {
            imageInfos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[2].imageView = whiteDummyTexture.view;
            imageInfos[2].sampler = whiteDummyTexture.sampler;
        }

        // 3: Ambient Occlusion
        if (aoTexture.view != VK_NULL_HANDLE) {
            imageInfos[3].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[3].imageView = aoTexture.view;
            imageInfos[3].sampler = aoTexture.sampler;
        }
        else {
            imageInfos[3].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfos[3].imageView = whiteDummyTexture.view;
            imageInfos[3].sampler = whiteDummyTexture.sampler;
        }



        VkDescriptorBufferInfo bufferInfo{};
        bufferInfo.buffer = defaultMaterialUboBuffer;
        bufferInfo.offset = 0;
        bufferInfo.range = 32;

        for (uint32_t i = 0; i < 4; i++) {
            descriptorWrite[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            descriptorWrite[i].dstSet = obj.textureDescriptor;
            descriptorWrite[i].dstBinding = i;
            descriptorWrite[i].dstArrayElement = 0;
            descriptorWrite[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            descriptorWrite[i].descriptorCount = 1;
            descriptorWrite[i].pImageInfo = &imageInfos[i];
        }

        descriptorWrite[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite[4].dstSet = obj.textureDescriptor;
        descriptorWrite[4].dstBinding = 4;
        descriptorWrite[4].dstArrayElement = 0;
        descriptorWrite[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptorWrite[4].descriptorCount = 1;
        descriptorWrite[4].pBufferInfo = &bufferInfo;


        vkUpdateDescriptorSets(device, 5, descriptorWrite, 0, nullptr);
        sendVertexAndIndexToGPU(&obj, mesh);

        index += 1;
        obj.index = index;
        objects.push_back(obj);
    }



    void renderAll(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout, const glm::mat4& viewProj) {
        for (const auto& obj : objects) {
            VkBuffer vertexBuffers[] = { obj.vertexBuffer };
            VkDeviceSize offsets[] = { 0 };
            vkCmdBindVertexBuffers(cmd, 0, 1, vertexBuffers, offsets);
            vkCmdBindIndexBuffer(cmd, obj.indexBuffer, 0, VK_INDEX_TYPE_UINT32);

            if (obj.textureDescriptor != VK_NULL_HANDLE) {
                vkCmdBindDescriptorSets(
                    cmd,
                    VK_PIPELINE_BIND_POINT_GRAPHICS,
                    pipelineLayout,
                    0,
                    1,
                    &obj.textureDescriptor,
                    0,
                    nullptr
                );
            }
            else {
              //  throw std::runtime_error("Object index " + std::to_string(obj.index) + " has VK_NULL_HANDLE textureDescriptor!");
            }

            MeshPushConstants push{};
            push.viewProj = viewProj;
            push.model = obj.getModelMatrix();

            vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(MeshPushConstants), &push);
            vkCmdDrawIndexed(cmd, obj.indexCount, 1, 0, 0, 0);
        }
    }


#include <unordered_set>

    void cleanup() {
        std::unordered_set<VkSampler> samplers;
        std::unordered_set<VkImageView> imageViews;
        std::unordered_set<VkImage> images;
        std::unordered_set<VkDeviceMemory> memories;

        auto collectTexture = [&](const TextureData& tex) {
            if (tex.sampler != VK_NULL_HANDLE) samplers.insert(tex.sampler);
            if (tex.view != VK_NULL_HANDLE) imageViews.insert(tex.view); // проверьте точные имена полей в TextureData
            if (tex.image != VK_NULL_HANDLE) images.insert(tex.image);
            if (tex.memory != VK_NULL_HANDLE) memories.insert(tex.memory);
            };

        for (auto& obj : objects) {
            if (obj.vertexBuffer != VK_NULL_HANDLE) {
                vkDestroyBuffer(device, obj.vertexBuffer, nullptr);
                vkFreeMemory(device, obj.vertexMemory, nullptr);
            }
            if (obj.indexBuffer != VK_NULL_HANDLE) {
                vkDestroyBuffer(device, obj.indexBuffer, nullptr);
                vkFreeMemory(device, obj.indexMemory, nullptr);
            }
            if (obj.materialBuffer != VK_NULL_HANDLE) {
                vkDestroyBuffer(device, obj.materialBuffer, nullptr);
                vkFreeMemory(device, obj.materialMemory, nullptr);
            }

            collectTexture(obj.texture);
            collectTexture(obj.normalTexture);
            collectTexture(obj.mrTexture);
            collectTexture(obj.aoTexture);
        }

        for (auto sampler : samplers) vkDestroySampler(device, sampler, nullptr);
        for (auto view : imageViews)  vkDestroyImageView(device, view, nullptr);
        for (auto image : images)     vkDestroyImage(device, image, nullptr);
        for (auto mem : memories)     vkFreeMemory(device, mem, nullptr);

        objects.clear();

        // Глобальные лейауты (убедитесь, что они удаляются ПОСЛЕ PipelineCreate::Destroy)
        if (textureSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(device, textureSetLayout, nullptr);
            textureSetLayout = VK_NULL_HANDLE;
        }
        if (shadowSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(device, shadowSetLayout, nullptr);
            shadowSetLayout = VK_NULL_HANDLE;
        }
    }

private:
    VkDevice device = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
        VkPhysicalDeviceMemoryProperties memProps;
        vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);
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
        vkCreateBuffer(device, &info, nullptr, &buf);

        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(device, buf, &req);

        VkMemoryAllocateInfo alloc{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        alloc.allocationSize = req.size;
        alloc.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
        vkAllocateMemory(device, &alloc, nullptr, &mem);
        vkBindBufferMemory(device, buf, mem, 0);
    }
};

inline Scene scene;
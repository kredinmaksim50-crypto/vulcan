#pragma once

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <stdexcept>
#include <string>

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <vector>
#include <array>
#include <cstdint>
#include <filesystem> 
#include "../../HelpLib/VulkanImageUtils.h"
#include "../../VulkanContext.h"
#include <iostream>


extern VulkanContext ctx;
extern VkCommandPool commandPool;



#include <stb_image.h>

struct Vertex 
{
    glm::vec3 pos{ 0.0f };
    glm::vec3 normal{ 0.0f, 1.0f, 0.0f };
    glm::vec2 uv{ 0.0f };
    glm::vec3 color{ 1.0f };

    static VkVertexInputBindingDescription getBindingDescription() {
        VkVertexInputBindingDescription binding{};
        binding.binding = 0;
        binding.stride = sizeof(Vertex);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return binding;
    }

    static std::array<VkVertexInputAttributeDescription, 4> getAttributeDescriptions() {
        return { {
            { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos) },
            { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal) },
            { 2, 0, VK_FORMAT_R32G32_SFLOAT,    offsetof(Vertex, uv) },
            { 3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color) }
        } };
    }

};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};


MeshData GenerateCubeMesh(float size = 1.0f, const glm::vec3& color = glm::vec3(1.0f));


MeshData GenerateSphereMesh(float radius = 0.5f, const glm::vec3& color = glm::vec3(1.0f));

MeshData GeneratePlaneMesh(float size, const glm::vec3& color = glm::vec3(1.0f));


// Не забудьте подключить в начале файла

MeshData GenerateLoadModelMesh(const aiScene* scene, const glm::vec3& defaultColor = glm::vec3(1.0f));

TextureData LoadModelTextureData(const aiScene* scene, const std::filesystem::path& modelDir, aiTextureType type, VkFormat format);




struct PBRMaterialInput;
#include "../../../MainCreateResurses.h"

TextureData CreateWhiteDummyTexture();

TextureData CreateNormalDummyTexture();

void CreateDefaultMaterialUBO();


struct PBRMaterialInput {
    std::string albedoPath = "";
    std::string normalPath = "";
    std::string metallicRoughnessPath = "";
    std::string aoPath = "";

    glm::vec4 baseColorFactor = glm::vec4(1.0f);
    float metallicFactor = 0.0f;
    float roughnessFactor = 0.5f;
    float aoFactor = 1.0f; // Имя совпадает с твоим PBRMaterialUBO!
};

TextureData LoadTextureFromFile(const std::string& filePath, VkFormat format);

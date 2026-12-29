#include "LoadModel.h"


TextureData CreateWhiteDummyTexture() {
    TextureData texData{};
    uint8_t whitePixel[4] = { 255, 255, 255, 255 };
    VkDeviceSize imageSize = 4;
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = imageSize;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(ctx.device, &bufferInfo, nullptr, &stagingBuffer);

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(ctx.device, stagingBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        ctx.physicalDevice,
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );
    vkAllocateMemory(ctx.device, &allocInfo, nullptr, &stagingBufferMemory);
    vkBindBufferMemory(ctx.device, stagingBuffer, stagingBufferMemory, 0);

    void* data;
    vkMapMemory(ctx.device, stagingBufferMemory, 0, imageSize, 0, &data);
    std::memcpy(data, whitePixel, 4);
    vkUnmapMemory(ctx.device, stagingBufferMemory);

    ImageCreateConfig imgConfig{};
    imgConfig.physicalDevice = ctx.physicalDevice;
    imgConfig.device = ctx.device;
    imgConfig.width = 1;
    imgConfig.height = 1;
    imgConfig.format = VK_FORMAT_R8G8B8A8_SRGB;
    imgConfig.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    createImage(imgConfig, texData.image, texData.memory);

    VkCommandBufferAllocateInfo cmdAllocInfo{};
    cmdAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAllocInfo.commandPool = commandPool;
    cmdAllocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(ctx.device, &cmdAllocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(commandBuffer, stagingBuffer, texData.image, 1, 1);
    transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(ctx.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(ctx.graphicsQueue);

    vkFreeCommandBuffers(ctx.device, commandPool, 1, &commandBuffer);
    vkDestroyBuffer(ctx.device, stagingBuffer, nullptr);
    vkFreeMemory(ctx.device, stagingBufferMemory, nullptr);

    ImageViewCreateConfig viewConfig{};
    viewConfig.device = ctx.device;
    viewConfig.image = texData.image;
    viewConfig.format = VK_FORMAT_R8G8B8A8_SRGB;
    texData.view = createImageView(viewConfig);

    SamplerCreateConfig samplerConfig{};
    samplerConfig.device = ctx.device;
    texData.sampler = createSampler(samplerConfig);

    return texData;
}

TextureData CreateNormalDummyTexture() {
    TextureData texData{};
    // Нейтральная сиреневая нормаль: X = 0.5 (128), Y = 0.5 (128), Z = 1.0 (255)
    uint8_t normalPixel[4] = { 128, 128, 255, 255 };
    VkDeviceSize imageSize = 4;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = imageSize;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(ctx.device, &bufferInfo, nullptr, &stagingBuffer);

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(ctx.device, stagingBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        ctx.physicalDevice,
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );
    vkAllocateMemory(ctx.device, &allocInfo, nullptr, &stagingBufferMemory);
    vkBindBufferMemory(ctx.device, stagingBuffer, stagingBufferMemory, 0);

    void* data;
    vkMapMemory(ctx.device, stagingBufferMemory, 0, imageSize, 0, &data);
    std::memcpy(data, normalPixel, 4);
    vkUnmapMemory(ctx.device, stagingBufferMemory);

    ImageCreateConfig imgConfig{};
    imgConfig.physicalDevice = ctx.physicalDevice;
    imgConfig.device = ctx.device;
    imgConfig.width = 1;
    imgConfig.height = 1;
    // ВАЖНО: Для карт нормалей используем UNORM (линейный формат), а не SRGB!
    imgConfig.format = VK_FORMAT_R8G8B8A8_UNORM;
    imgConfig.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    createImage(imgConfig, texData.image, texData.memory);

    VkCommandBufferAllocateInfo cmdAllocInfo{};
    cmdAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAllocInfo.commandPool = commandPool;
    cmdAllocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(ctx.device, &cmdAllocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(commandBuffer, stagingBuffer, texData.image, 1, 1);
    transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(ctx.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(ctx.graphicsQueue);

    vkFreeCommandBuffers(ctx.device, commandPool, 1, &commandBuffer);
    vkDestroyBuffer(ctx.device, stagingBuffer, nullptr);
    vkFreeMemory(ctx.device, stagingBufferMemory, nullptr);

    ImageViewCreateConfig viewConfig{};
    viewConfig.device = ctx.device;
    viewConfig.image = texData.image;
    // Формат View должен совпадать с форматом Image (UNORM)
    viewConfig.format = VK_FORMAT_R8G8B8A8_UNORM;
    texData.view = createImageView(viewConfig);

    SamplerCreateConfig samplerConfig{};
    samplerConfig.device = ctx.device;
    texData.sampler = createSampler(samplerConfig);

    return texData;
}

void CreateDefaultMaterialUBO() {
    PBRMaterialUBO defaultData{}; // Сразу заполнено дефолтными значениями
    VkDeviceSize bufferSize = sizeof(PBRMaterialUBO);

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = bufferSize;
    bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(ctx.device, &bufferInfo, nullptr, &defaultMaterialUboBuffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to create default material UBO buffer!");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(ctx.device, defaultMaterialUboBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        ctx.physicalDevice,
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );

    if (vkAllocateMemory(ctx.device, &allocInfo, nullptr, &defaultMaterialUboMemory) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate default material UBO memory!");
    }

    vkBindBufferMemory(ctx.device, defaultMaterialUboBuffer, defaultMaterialUboMemory, 0);

    // Копируем стандартные настройки в буфер один раз
    void* data;
    vkMapMemory(ctx.device, defaultMaterialUboMemory, 0, bufferSize, 0, &data);
    std::memcpy(data, &defaultData, sizeof(PBRMaterialUBO));
    vkUnmapMemory(ctx.device, defaultMaterialUboMemory);
}


MeshData GenerateCubeMesh(float size, const glm::vec3& color) {
    float h = size * 0.5f;
    MeshData mesh;

    // Нормализация диагонального вектора (1, 1, 1) -> ~0.57735f
    float n = 1.0f / std::sqrt(3.0f);

    mesh.vertices = {
        // Передняя грань (Z+) -> нормаль (0, 0, 1)
        { {-h, -h,  h}, { 0.0f,  0.0f,  1.0f}, {0, 0}, color }, // 0
        { { h, -h,  h}, { 0.0f,  0.0f,  1.0f}, {1, 0}, color }, // 1
        { { h,  h,  h}, { 0.0f,  0.0f,  1.0f}, {1, 1}, color }, // 2
        { {-h,  h,  h}, { 0.0f,  0.0f,  1.0f}, {0, 1}, color }, // 3

        // Задняя грань (Z-) -> нормаль (0, 0, -1)
        { { h, -h, -h}, { 0.0f,  0.0f, -1.0f}, {0, 0}, color }, // 4
        { {-h, -h, -h}, { 0.0f,  0.0f, -1.0f}, {1, 0}, color }, // 5
        { {-h,  h, -h}, { 0.0f,  0.0f, -1.0f}, {1, 1}, color }, // 6
        { { h,  h, -h}, { 0.0f,  0.0f, -1.0f}, {0, 1}, color }, // 7

        // Левая грань (X-) -> нормаль (-1, 0, 0)
        { {-h, -h, -h}, {-1.0f,  0.0f,  0.0f}, {0, 0}, color }, // 8
        { {-h, -h,  h}, {-1.0f,  0.0f,  0.0f}, {1, 0}, color }, // 9
        { {-h,  h,  h}, {-1.0f,  0.0f,  0.0f}, {1, 1}, color }, // 10
        { {-h,  h, -h}, {-1.0f,  0.0f,  0.0f}, {0, 1}, color }, // 11

        // Правая грань (X+) -> нормаль (1, 0, 0)
        { { h, -h,  h}, { 1.0f,  0.0f,  0.0f}, {0, 0}, color }, // 12
        { { h, -h, -h}, { 1.0f,  0.0f,  0.0f}, {1, 0}, color }, // 13
        { { h,  h, -h}, { 1.0f,  0.0f,  0.0f}, {1, 1}, color }, // 14
        { { h,  h,  h}, { 1.0f,  0.0f,  0.0f}, {0, 1}, color }, // 15

        // Верхняя грань (Y+) -> нормаль (0, 1, 0)
        { {-h,  h,  h}, { 0.0f,  1.0f,  0.0f}, {0, 0}, color }, // 16
        { { h,  h,  h}, { 0.0f,  1.0f,  0.0f}, {1, 0}, color }, // 17
        { { h,  h, -h}, { 0.0f,  1.0f,  0.0f}, {1, 1}, color }, // 18
        { {-h,  h, -h}, { 0.0f,  1.0f,  0.0f}, {0, 1}, color }, // 19

        // Нижняя грань (Y-) -> нормаль (0, -1, 0)
        { {-h, -h, -h}, { 0.0f, -1.0f,  0.0f}, {0, 0}, color }, // 20
        { { h, -h, -h}, { 0.0f, -1.0f,  0.0f}, {1, 0}, color }, // 21
        { { h, -h,  h}, { 0.0f, -1.0f,  0.0f}, {1, 1}, color }, // 22
        { {-h, -h,  h}, { 0.0f, -1.0f,  0.0f}, {0, 1}, color }  // 23
    };


    mesh.indices = {
     0,  1,  2,   2,  3,  0,  // Передняя
     4,  5,  6,   6,  7,  4,  // Задняя
     8,  9,  10,  10, 11, 8,  // Левая
     12, 13, 14,  14, 15, 12, // Правая
     16, 17, 18,  18, 19, 16, // Верхняя
     20, 21, 22,  22, 23, 20  // Нижняя
    };

    return mesh;
}

 MeshData GenerateSphereMesh(float radius, const glm::vec3& color) {
    MeshData mesh;
    const unsigned int rings = 32;
    const unsigned int sectors = 32;
    const float PI = 3.14159265359f;

    float R = 1.0f / static_cast<float>(rings);
    float S = 1.0f / static_cast<float>(sectors);

    for (unsigned int r = 0; r <= rings; ++r) {
        for (unsigned int s = 0; s <= sectors; ++s) {
            float y = std::cos(PI * r * R);
            float x = std::cos(2.0f * PI * s * S) * std::sin(PI * r * R);
            float z = std::sin(2.0f * PI * s * S) * std::sin(PI * r * R);

            glm::vec3 normal(x, y, z);
            mesh.vertices.push_back({ normal * radius, normal, { 1.0f - (s * S), 1.0f - (r * R) }, color });
        }
    }

    for (unsigned int r = 0; r < rings; ++r) {
        for (unsigned int s = 0; s < sectors; ++s) {
            unsigned int curRow = r * (sectors + 1);
            unsigned int nextRow = (r + 1) * (sectors + 1);

            unsigned int i0 = curRow + s;
            unsigned int i1 = nextRow + s;
            unsigned int i2 = nextRow + (s + 1);
            unsigned int i3 = curRow + (s + 1);

            mesh.indices.push_back(i0);
            mesh.indices.push_back(i2);
            mesh.indices.push_back(i1);

            mesh.indices.push_back(i2);
            mesh.indices.push_back(i0);
            mesh.indices.push_back(i3);

        }
    }

    return mesh;
}

 MeshData GeneratePlaneMesh(float size, const glm::vec3& color) {
    MeshData mesh{};
    float half = size * 0.5f;

    // Нормаль смотрит строго вверх по оси Y
    glm::vec3 normal(0.0f, 1.0f, 0.0f);

    // Заполняем 4 угловые вершины в плоскости XZ
    Vertex v0{};
    v0.pos = glm::vec3(-half, 0.0f, -half);
    v0.normal = normal;
    v0.uv = glm::vec2(0.0f, 0.0f);
    v0.color = color;

    Vertex v1{};
    v1.pos = glm::vec3(half, 0.0f, -half);
    v1.normal = normal;
    v1.uv = glm::vec2(1.0f, 0.0f);
    v1.color = color;

    Vertex v2{};
    v2.pos = glm::vec3(half, 0.0f, half);
    v2.normal = normal;
    v2.uv = glm::vec2(1.0f, 1.0f);
    v2.color = color;

    Vertex v3{};
    v3.pos = glm::vec3(-half, 0.0f, half);
    v3.normal = normal;
    v3.uv = glm::vec2(0.0f, 1.0f);
    v3.color = color;

    mesh.vertices = { v0, v1, v2, v3 };

    // 6 индексов для двух треугольников (по часовой стрелке)
    mesh.indices = {
        0, 2, 1,
        2, 0, 3
    };

    return mesh;
}

 glm::mat4 AssimpToGlmMatrix(const aiMatrix4x4& from) {
     glm::mat4 to;
     to[0][0] = from.a1; to[1][0] = from.a2; to[2][0] = from.a3; to[3][0] = from.a4;
     to[0][1] = from.b1; to[1][1] = from.b2; to[2][1] = from.b3; to[3][1] = from.b4;
     to[0][2] = from.c1; to[1][2] = from.c2; to[2][2] = from.c3; to[3][2] = from.c4;
     to[0][3] = from.d1; to[1][3] = from.d2; to[2][3] = from.d3; to[3][3] = from.d4;
     return to;
 }

 // Рекурсивный обход узлов сцены с учётом позиций, поворотов и масштаба
 void ProcessNode(aiNode* node, const aiScene* scene, const glm::mat4& parentTransform, MeshData& mesh, const glm::vec3& defaultColor) {
     glm::mat4 nodeTransform = parentTransform * AssimpToGlmMatrix(node->mTransformation);
     glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(nodeTransform)));

     for (unsigned int i = 0; i < node->mNumMeshes; i++) {
         aiMesh* ai_mesh = scene->mMeshes[node->mMeshes[i]];
         uint32_t vertexOffset = static_cast<uint32_t>(mesh.vertices.size());

         for (unsigned int v = 0; v < ai_mesh->mNumVertices; v++) {
             Vertex vertex{};

             // Переводим позицию вершины в реальные мировые координаты карты!
             glm::vec4 worldPos = nodeTransform * glm::vec4(ai_mesh->mVertices[v].x, ai_mesh->mVertices[v].y, ai_mesh->mVertices[v].z, 1.0f);
             vertex.pos = glm::vec3(worldPos);

             if (ai_mesh->HasNormals()) {
                 glm::vec3 norm(ai_mesh->mNormals[v].x, ai_mesh->mNormals[v].y, ai_mesh->mNormals[v].z);
                 vertex.normal = glm::normalize(normalMatrix * norm);
             }

             if (ai_mesh->mTextureCoords[0]) {
                 vertex.uv = { ai_mesh->mTextureCoords[0][v].x, ai_mesh->mTextureCoords[0][v].y };
             }
             else {
                 vertex.uv = { 0.0f, 0.0f };
             }

             if (ai_mesh->HasVertexColors(0)) {
                 vertex.color = { ai_mesh->mColors[0][v].r, ai_mesh->mColors[0][v].g, ai_mesh->mColors[0][v].b };
             }
             else {
                 vertex.color = defaultColor;
             }

             mesh.vertices.push_back(vertex);
         }

         for (unsigned int f = 0; f < ai_mesh->mNumFaces; f++) {
             aiFace face = ai_mesh->mFaces[f];
             for (unsigned int j = 0; j < face.mNumIndices; j++) {
                 mesh.indices.push_back(face.mIndices[j] + vertexOffset);
             }
         }
     }

     for (unsigned int i = 0; i < node->mNumChildren; i++) {
         ProcessNode(node->mChildren[i], scene, nodeTransform, mesh, defaultColor);
     }
 }



// Не забудьте подключить в начале файла

 MeshData GenerateLoadModelMesh(const aiScene* scene, const glm::vec3& defaultColor) {
     MeshData mesh;
     if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
         throw std::runtime_error("Ошибка Assimp: невалидная сцена!");
     }

     ProcessNode(scene->mRootNode, scene, glm::mat4(1.0f), mesh, defaultColor);
     return mesh;
 }





 




 TextureData LoadModelTextureData(const aiScene* scene, const std::filesystem::path& modelDir, aiTextureType type, VkFormat format) {
     TextureData texData{};
     if (!scene || !scene->HasMeshes()) {
         return texData;
     }

     aiString texPath;
     bool foundTexture = false;

     for (unsigned int i = 0; i < scene->mNumMeshes; i++) {
         aiMesh* mesh = scene->mMeshes[i];
         if (mesh->HasTextureCoords(0)) {
             aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
             if (material->GetTexture(type, 0, &texPath) == AI_SUCCESS ||
                 (type == aiTextureType_BASE_COLOR && material->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) ||
                 (type == aiTextureType_METALNESS && material->GetTexture(aiTextureType_DIFFUSE_ROUGHNESS, 0, &texPath) == AI_SUCCESS) ||
                 (type == aiTextureType_AMBIENT_OCCLUSION && material->GetTexture(aiTextureType_LIGHTMAP, 0, &texPath) == AI_SUCCESS)) {
                 foundTexture = true;
                 break;
             }
         }
     }

     if (!foundTexture) {
         return texData;
     }

     int width = 0, height = 0, channels = 0;
     stbi_uc* pixels = nullptr;

     const aiTexture* embeddedTex = scene->GetEmbeddedTexture(texPath.C_Str());
     if (embeddedTex != nullptr) {
         if (embeddedTex->mHeight == 0) {
             pixels = stbi_load_from_memory(
                 reinterpret_cast<const stbi_uc*>(embeddedTex->pcData),
                 embeddedTex->mWidth,
                 &width, &height, &channels, STBI_rgb_alpha
             );
         }
     }
     else {
         std::string fullTexPath = (modelDir / texPath.C_Str()).string();
         pixels = stbi_load(fullTexPath.c_str(), &width, &height, &channels, STBI_rgb_alpha);
     }

     if (!pixels) {
         return texData;
     }

     VkDeviceSize imageSize = static_cast<VkDeviceSize>(width) * height * 4;

     VkBuffer stagingBuffer;
     VkDeviceMemory stagingBufferMemory;

     VkBufferCreateInfo bufferInfo{};
     bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
     bufferInfo.size = imageSize;
     bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
     bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
     vkCreateBuffer(ctx.device, &bufferInfo, nullptr, &stagingBuffer);

     VkMemoryRequirements memRequirements;
     vkGetBufferMemoryRequirements(ctx.device, stagingBuffer, &memRequirements);

     VkMemoryAllocateInfo allocInfo{};
     allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
     allocInfo.allocationSize = memRequirements.size;
     allocInfo.memoryTypeIndex = findMemoryType(
         ctx.physicalDevice,
         memRequirements.memoryTypeBits,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
     );
     vkAllocateMemory(ctx.device, &allocInfo, nullptr, &stagingBufferMemory);
     vkBindBufferMemory(ctx.device, stagingBuffer, stagingBufferMemory, 0);

     void* data;
     vkMapMemory(ctx.device, stagingBufferMemory, 0, imageSize, 0, &data);
     std::memcpy(data, pixels, static_cast<size_t>(imageSize));
     vkUnmapMemory(ctx.device, stagingBufferMemory);

     stbi_image_free(pixels);

     ImageCreateConfig imgConfig{};
     imgConfig.physicalDevice = ctx.physicalDevice;
     imgConfig.device = ctx.device;
     imgConfig.width = static_cast<uint32_t>(width);
     imgConfig.height = static_cast<uint32_t>(height);
     imgConfig.format = format;
     imgConfig.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
     createImage(imgConfig, texData.image, texData.memory);

     VkCommandBufferAllocateInfo cmdAllocInfo{};
     cmdAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
     cmdAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
     cmdAllocInfo.commandPool = commandPool;
     cmdAllocInfo.commandBufferCount = 1;

     VkCommandBuffer commandBuffer;
     vkAllocateCommandBuffers(ctx.device, &cmdAllocInfo, &commandBuffer);

     VkCommandBufferBeginInfo beginInfo{};
     beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
     beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
     vkBeginCommandBuffer(commandBuffer, &beginInfo);

     transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
     copyBufferToImage(commandBuffer, stagingBuffer, texData.image, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
     transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

     vkEndCommandBuffer(commandBuffer);

     VkSubmitInfo submitInfo{};
     submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
     submitInfo.commandBufferCount = 1;
     submitInfo.pCommandBuffers = &commandBuffer;

     vkQueueSubmit(ctx.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
     vkQueueWaitIdle(ctx.graphicsQueue);

     vkFreeCommandBuffers(ctx.device, commandPool, 1, &commandBuffer);
     vkDestroyBuffer(ctx.device, stagingBuffer, nullptr);
     vkFreeMemory(ctx.device, stagingBufferMemory, nullptr);

     ImageViewCreateConfig viewConfig{};
     viewConfig.device = ctx.device;
     viewConfig.image = texData.image;
     viewConfig.format = format;
     texData.view = createImageView(viewConfig);

     SamplerCreateConfig samplerConfig{};
     samplerConfig.device = ctx.device;
     texData.sampler = createSampler(samplerConfig);

     return texData;
 }


TextureData LoadTextureFromFile(const std::string& filePath, VkFormat format) {
    TextureData texData{};
    if (filePath.empty()) return texData;

    int width = 0, height = 0, channels = 0;
    stbi_uc* pixels = stbi_load(filePath.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        std::cerr << "Не удалось загрузить текстуру: " << filePath << std::endl;
        return texData;
    }

    VkDeviceSize imageSize = static_cast<VkDeviceSize>(width) * height * 4;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = imageSize;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(ctx.device, &bufferInfo, nullptr, &stagingBuffer);

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(ctx.device, stagingBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        ctx.physicalDevice,
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    );
    vkAllocateMemory(ctx.device, &allocInfo, nullptr, &stagingBufferMemory);
    vkBindBufferMemory(ctx.device, stagingBuffer, stagingBufferMemory, 0);

    void* data;
    vkMapMemory(ctx.device, stagingBufferMemory, 0, imageSize, 0, &data);
    std::memcpy(data, pixels, static_cast<size_t>(imageSize));
    vkUnmapMemory(ctx.device, stagingBufferMemory);

    stbi_image_free(pixels);

    ImageCreateConfig imgConfig{};
    imgConfig.physicalDevice = ctx.physicalDevice;
    imgConfig.device = ctx.device;
    imgConfig.width = static_cast<uint32_t>(width);
    imgConfig.height = static_cast<uint32_t>(height);
    imgConfig.format = format;
    imgConfig.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    createImage(imgConfig, texData.image, texData.memory);

    VkCommandBufferAllocateInfo cmdAllocInfo{};
    cmdAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAllocInfo.commandPool = commandPool;
    cmdAllocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(ctx.device, &cmdAllocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(commandBuffer, stagingBuffer, texData.image, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
    transitionImageLayout(commandBuffer, texData.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    vkQueueSubmit(ctx.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(ctx.graphicsQueue);

    vkFreeCommandBuffers(ctx.device, commandPool, 1, &commandBuffer);
    vkDestroyBuffer(ctx.device, stagingBuffer, nullptr);
    vkFreeMemory(ctx.device, stagingBufferMemory, nullptr);

    ImageViewCreateConfig viewConfig{};
    viewConfig.device = ctx.device;
    viewConfig.image = texData.image;
    viewConfig.format = format;
    texData.view = createImageView(viewConfig);

    SamplerCreateConfig samplerConfig{};
    samplerConfig.device = ctx.device;
    texData.sampler = createSampler(samplerConfig);

    return texData;
}



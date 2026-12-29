#pragma once
#include "main.h"

#include <array>

struct PBRMaterialUBO {
	alignas(16) glm::vec4 baseColorFactor = glm::vec4(1.0f);
	alignas(4)  float metallicFactor = 0.0f;
	alignas(4)  float roughnessFactor = 0.5f;
	alignas(4)  float aoFactor = 1.0f;
	alignas(4)  float padding = 0.0f;
};


struct ShadowUBO {
	glm::vec4 cascadeSplits;	 // x = 12.0, y = 40.0, z = 120.0, w = 0.0
	glm::vec4 cascadeRadii;			// x = radius0, y = radius1, z = radius2, w = 0.0
	glm::mat4 cascadeMatrices[3];  // 3 матрицы для каждого каскада
	glm::mat4 cameraView;          // Матрица вида камеры (нужна для расчёта глубины каскада)
	glm::vec4 lightDir;            // xyz = направление ОТ поверхности К солнцу
	glm::vec4 cameraPos;           // xyz = позиция камеры
};

 
 TextureData CreateWhiteDummyTexture();
 TextureData CreateNormalDummyTexture();
 void CreateDefaultMaterialUBO();


#include "vulcan/HelpLib/VulkanImageUtils.h"



 inline void createBufferDepth()
{
	{
		const VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;

		// Настройка и создание VkImage + памяти
		{
			ImageCreateConfigs = {};
			ImageCreateConfigs.physicalDevice = ctx.physicalDevice;
			ImageCreateConfigs.device = ctx.device;
			ImageCreateConfigs.width = swapchain.extent.width;
			ImageCreateConfigs.height = swapchain.extent.height;
			ImageCreateConfigs.format = depthFormat;
			ImageCreateConfigs.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;

			createImage(ImageCreateConfigs, depthImage, depthImageMemory);
		}

		// Настройка и создание VkImageView
		{
			ImageViewCreateConfigs = {};
			ImageViewCreateConfigs.device = ctx.device;
			ImageViewCreateConfigs.image = depthImage;
			ImageViewCreateConfigs.format = depthFormat;
			ImageViewCreateConfigs.aspectFlags = VK_IMAGE_ASPECT_DEPTH_BIT;

			depthImageView = createImageView(ImageViewCreateConfigs);
		}
	}
}

 inline void DescriptorSetLayoutBinding()
{
	{
		// Создаём массив из 5 слотов для PBR (4 текстуры + 1 буфер с факторами)
		std::array<VkDescriptorSetLayoutBinding, 5> bindings{};

		// 0: Albedo (Base Color) — то, что у вас уже было в binding 0
		bindings[0].binding = 0;
		bindings[0].descriptorCount = 1;
		bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[0].pImmutableSamplers = nullptr;
		bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// 1: Normal Map (карта нормалей)
		bindings[1].binding = 1;
		bindings[1].descriptorCount = 1;
		bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[1].pImmutableSamplers = nullptr;
		bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// 2: Metallic-Roughness Map (металличность и шероховатость)
		bindings[2].binding = 2;
		bindings[2].descriptorCount = 1;
		bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[2].pImmutableSamplers = nullptr;
		bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// 3: Ambient Occlusion Map (затенение)
		bindings[3].binding = 3;
		bindings[3].descriptorCount = 1;
		bindings[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		bindings[3].pImmutableSamplers = nullptr;
		bindings[3].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		// 4: UBO с числовыми множителями (baseColorFactor, metallic, roughness)
		bindings[4].binding = 4;
		bindings[4].descriptorCount = 1;
		bindings[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		bindings[4].pImmutableSamplers = nullptr;
		bindings[4].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkDescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
		layoutInfo.pBindings = bindings.data();

		if (vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, nullptr, &textureSetLayout) != VK_SUCCESS) {
			throw std::runtime_error("failed to create descriptor set layout!");
		}

	}


	VkDescriptorSetLayoutBinding bindings[3]{};

	// binding 0: compare sampler (как было)
	bindings[0].binding = 0;
	bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	bindings[0].descriptorCount = 1;
	bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	bindings[0].pImmutableSamplers = nullptr;

	// binding 1: uniform buffer (как было — НЕ трогаем)
	bindings[1].binding = 1;
	bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	bindings[1].descriptorCount = 1;
	bindings[1].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; 
	bindings[1].pImmutableSamplers = nullptr;

	// binding 2: raw sampler (новый — на свободный binding)
	bindings[2].binding = 2;
	bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	bindings[2].descriptorCount = 1;
	bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	bindings[2].pImmutableSamplers = nullptr;

	VkDescriptorSetLayoutCreateInfo layoutInfo{};
	layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	layoutInfo.bindingCount = 3;
	layoutInfo.pBindings = bindings;

	if (vkCreateDescriptorSetLayout(ctx.device, &layoutInfo, nullptr, &shadowSetLayout) != VK_SUCCESS) {
		throw std::runtime_error("Не удалось создать shadowSetLayout!");
	}



	
}

 inline void createBufferForShadow(VulkanContext ctx)
{

	 VkImage outImage = VK_NULL_HANDLE;

	 ImageCreateConfig shadowImageConfig{};
	 shadowImageConfig.physicalDevice = ctx.physicalDevice;
	 shadowImageConfig.device = ctx.device;
	 shadowImageConfig.width = 4096;
	 shadowImageConfig.height = 4096;
	 shadowImageConfig.arrayLayers = 3; // <-- Добавь это поле в структуру ImageCreateConfig и передай в VkImageCreateInfo!
	 shadowImageConfig.format = VK_FORMAT_D32_SFLOAT;
	 shadowImageConfig.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

	 createImage(shadowImageConfig, outImage, shadowImageMemory);

	 // 1. Общий View (2D_ARRAY) для чтения всех 3 слоёв во фрагментном шейдере
	 VkImageViewCreateInfo arrayViewInfo{};
	 arrayViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	 arrayViewInfo.image = outImage;
	 arrayViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
	 arrayViewInfo.format = VK_FORMAT_D32_SFLOAT;
	 arrayViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
	 arrayViewInfo.subresourceRange.baseMipLevel = 0;
	 arrayViewInfo.subresourceRange.levelCount = 1;
	 arrayViewInfo.subresourceRange.baseArrayLayer = 0;
	 arrayViewInfo.subresourceRange.layerCount = 3;

	 VkImageView ImageView = VK_NULL_HANDLE;
	 if (vkCreateImageView(ctx.device, &arrayViewInfo, nullptr, &ImageView) != VK_SUCCESS) {
		 throw std::runtime_error("Не удалось создать array ImageView для теней!");
	 }

	 // 2. Три отдельных View (по 1 слою) для отрисовки каждого каскада в Shadow Pass
	 for (uint32_t i = 0; i < 3; ++i) {
		 VkImageViewCreateInfo layerViewInfo{};
		 layerViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		 layerViewInfo.image = outImage;
		 layerViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		 layerViewInfo.format = VK_FORMAT_D32_SFLOAT;
		 layerViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
		 layerViewInfo.subresourceRange.baseMipLevel = 0;
		 layerViewInfo.subresourceRange.levelCount = 1;
		 layerViewInfo.subresourceRange.baseArrayLayer = i;
		 layerViewInfo.subresourceRange.layerCount = 1;

		 if (vkCreateImageView(ctx.device, &layerViewInfo, nullptr, &cascadeImageViews[i]) != VK_SUCCESS) {
			 throw std::runtime_error("Не удалось создать layer ImageView для каскада!");
		 }
	 }

	 SamplerCreateConfig shadowSamplerConfig{};
	 shadowSamplerConfig.device = ctx.device;
	 shadowSamplerConfig.magFilter = VK_FILTER_LINEAR;
	 shadowSamplerConfig.minFilter = VK_FILTER_LINEAR;
	 shadowSamplerConfig.addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
	 shadowSamplerConfig.anisotropyEnable = VK_FALSE;
	 shadowSamplerConfig.maxAnisotropy = 1.0f;
	 shadowSamplerConfig.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
	 shadowSamplerConfig.compareEnable = VK_TRUE;
	 shadowSamplerConfig.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

	 SamplerCreateConfig shadowRawSamplerConfig{};
	 shadowRawSamplerConfig.device = ctx.device;
	 shadowRawSamplerConfig.magFilter = VK_FILTER_NEAREST;
	 shadowRawSamplerConfig.minFilter = VK_FILTER_NEAREST;
	 shadowRawSamplerConfig.addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
	 shadowRawSamplerConfig.anisotropyEnable = VK_FALSE;
	 shadowRawSamplerConfig.maxAnisotropy = 1.0f;
	 shadowRawSamplerConfig.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
	 shadowRawSamplerConfig.compareEnable = VK_FALSE;

	 VkSampler sampler = createSampler(shadowSamplerConfig);
	 VkSampler sampler2 = createSampler(shadowRawSamplerConfig);

	 ImageViewss = ImageView;
	 ImageViews = outImage;
	 samplers = sampler;
	 samplers2 = sampler2;



	// =========================================================
// 1. СНАЧАЛА создаём Uniform Buffer для данных солнца
// =========================================================
	


	VkDeviceSize uboSize = sizeof(ShadowUBO);

	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = uboSize;
	bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	if (vkCreateBuffer(ctx.device, &bufferInfo, nullptr, &shadowUboBuffer) != VK_SUCCESS) {
		throw std::runtime_error("Не удалось создать shadowUboBuffer!");
	}

	VkMemoryRequirements memReqs;
	vkGetBufferMemoryRequirements(ctx.device, shadowUboBuffer, &memReqs);

	VkPhysicalDeviceMemoryProperties memProperties;
	vkGetPhysicalDeviceMemoryProperties(ctx.physicalDevice, &memProperties);
	uint32_t memTypeIndex = 0;
	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
		if ((memReqs.memoryTypeBits & (1 << i)) &&
			((memProperties.memoryTypes[i].propertyFlags & (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) == (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))) {
			memTypeIndex = i;
			break;
		}
	}

	VkMemoryAllocateInfo memAllocInfo{};
	memAllocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	memAllocInfo.allocationSize = memReqs.size;
	memAllocInfo.memoryTypeIndex = memTypeIndex;

	if (vkAllocateMemory(ctx.device, &memAllocInfo, nullptr, &shadowUboMemory) != VK_SUCCESS) {
		throw std::runtime_error("Не удалось выделить память под shadowUboBuffer!");
	}

	vkBindBufferMemory(ctx.device, shadowUboBuffer, shadowUboMemory, 0);
	vkMapMemory(ctx.device, shadowUboMemory, 0, uboSize, 0, &shadowUboMapped);


	// =========================================================
	// 2. ТЕПЕРЬ выделяем и заполняем DescriptorSet (сразу 2 биндинга)
	// =========================================================
	VkDescriptorSetAllocateInfo dsAllocInfo{};
	dsAllocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	dsAllocInfo.descriptorPool = descriptorPool;
	dsAllocInfo.descriptorSetCount = 1;
	dsAllocInfo.pSetLayouts = &shadowSetLayout;

	if (vkAllocateDescriptorSets(ctx.device, &dsAllocInfo, &shadowDescriptorSet) != VK_SUCCESS) {
		throw std::runtime_error("Не удалось выделить shadowDescriptorSet!");
	}

	// Описание картинки теней (binding = 0)
	VkDescriptorImageInfo imageInfo{};
	imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	imageInfo.imageView = ImageView; // Ваш VkImageView карты теней
	imageInfo.sampler = sampler;     // Ваш VkSampler карты теней

	// Описание буфера солнца (binding = 1)
	VkDescriptorBufferInfo uboBufferInfo{};
	uboBufferInfo.buffer = shadowUboBuffer;
	uboBufferInfo.offset = 0;
	uboBufferInfo.range = sizeof(ShadowUBO);

	VkDescriptorImageInfo rawImageInfo{};
	rawImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;;
	rawImageInfo.imageView = ImageView;              // ← та же текстура
	rawImageInfo.sampler = samplers2;

	VkWriteDescriptorSet descriptorWrites[3]{};

	descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	descriptorWrites[0].dstSet = shadowDescriptorSet;
	descriptorWrites[0].dstBinding = 0;
	descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	descriptorWrites[0].descriptorCount = 1;
	descriptorWrites[0].pImageInfo = &imageInfo;

	descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	descriptorWrites[1].dstSet = shadowDescriptorSet;
	descriptorWrites[1].dstBinding = 1;
	descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	descriptorWrites[1].descriptorCount = 1;
	descriptorWrites[1].pBufferInfo = &uboBufferInfo;

	descriptorWrites[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	descriptorWrites[2].dstSet = shadowDescriptorSet;
	descriptorWrites[2].dstBinding = 2;
	descriptorWrites[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	descriptorWrites[2].descriptorCount = 1;
	descriptorWrites[2].pImageInfo = &rawImageInfo;

	vkUpdateDescriptorSets(ctx.device, 3, descriptorWrites, 0, nullptr);

}

inline void createPoolAndTecxture() // создания затычек и пула
{
	{
		uint32_t maxMaterials = 100;

		VkDescriptorPoolSize poolSizes[4]{};

		// Слот 0: Текстуры (как и было)
		poolSizes[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		poolSizes[0].descriptorCount = maxMaterials * 5;

		// Слот 1: Uniform-буферы (для матрицы солнца и будущего света)
		poolSizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		poolSizes[1].descriptorCount = maxMaterials;

		// Слот 2: Отдельные сэмплеры (для ImGui)
		poolSizes[2].type = VK_DESCRIPTOR_TYPE_SAMPLER;
		poolSizes[2].descriptorCount = 10;

		poolSizes[3].type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		poolSizes[3].descriptorCount = 10;

		VkDescriptorPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
		poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
		poolInfo.poolSizeCount = 4;
		poolInfo.pPoolSizes = poolSizes;
		poolInfo.maxSets = 100;

		if (vkCreateDescriptorPool(ctx.device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS) {
			throw std::runtime_error("failed to create descriptor pool!");
		}

		whiteDummyTexture = CreateWhiteDummyTexture();
		normalDummyTexture = CreateNormalDummyTexture();
		CreateDefaultMaterialUBO();

		VkDescriptorSetAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		allocInfo.descriptorPool = descriptorPool;
		allocInfo.descriptorSetCount = 1;
		allocInfo.pSetLayouts = &textureSetLayout;

		if (vkAllocateDescriptorSets(ctx.device, &allocInfo, &defaultWhiteDescriptor) != VK_SUCCESS) {
			throw std::runtime_error("failed to allocate default white descriptor set!");
		}

		std::array<VkDescriptorImageInfo, 4> imageInfos{};

		// Ячейка [0] -> для биндинга 0 (Albedo)
		imageInfos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		imageInfos[0].imageView = whiteDummyTexture.view;
		imageInfos[0].sampler = whiteDummyTexture.sampler;

		// Ячейка [1] -> для биндинга 1 (Normal Map)
		imageInfos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		imageInfos[1].imageView = normalDummyTexture.view;
		imageInfos[1].sampler = normalDummyTexture.sampler;

		// Ячейка [2] -> для биндинга 2 (Metallic-Roughness)
		imageInfos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		imageInfos[2].imageView = whiteDummyTexture.view;
		imageInfos[2].sampler = whiteDummyTexture.sampler;

		// Ячейка [3] -> для биндинга 3 (Ambient Occlusion)
		imageInfos[3].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		imageInfos[3].imageView = whiteDummyTexture.view;
		imageInfos[3].sampler = whiteDummyTexture.sampler;


		VkDescriptorBufferInfo bufferInfo{};
		bufferInfo.buffer = defaultMaterialUboBuffer;
		bufferInfo.offset = 0;
		bufferInfo.range = sizeof(PBRMaterialUBO);

		// 2. Создаём массив из 5 записей (по одной на каждый биндинг)
		std::array<VkWriteDescriptorSet, 5> descriptorWrites{};

		// Заполняем первые 4 записи для текстур (биндинги 0, 1, 2, 3)
		for (uint32_t i = 0; i < 4; i++) {
			descriptorWrites[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			descriptorWrites[i].dstSet = defaultWhiteDescriptor;
			descriptorWrites[i].dstBinding = i; // 0, 1, 2, 3
			descriptorWrites[i].dstArrayElement = 0;
			descriptorWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			descriptorWrites[i].descriptorCount = 1;
			descriptorWrites[i].pImageInfo = &imageInfos[i]; // Берём i-ю ячейку!
		}

		// Заполняем 5-ю запись для Uniform-буфера (биндинг 4)
		descriptorWrites[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		descriptorWrites[4].dstSet = defaultWhiteDescriptor;
		descriptorWrites[4].dstBinding = 4;
		descriptorWrites[4].dstArrayElement = 0;
		descriptorWrites[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		descriptorWrites[4].descriptorCount = 1;
		descriptorWrites[4].pBufferInfo = &bufferInfo; // Здесь pBufferInfo вместо pImageInfo!


		vkUpdateDescriptorSets(ctx.device, static_cast<uint32_t>(descriptorWrites.size()), descriptorWrites.data(), 0, nullptr);
	}
}
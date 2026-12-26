#pragma once

#include "../../../main.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <vulkan/vulkan.h>
#include <vector>



void selectModel(int index)
{
	selectModels = index;
}

#include <thread>
#include <chrono>
#include <glm/glm.hpp>
#include <glm/common.hpp>

void transformModel(glm::vec3 NewPosition, float time)
{
    glm::vec3 oldPosition = scene.objects[selectModels].position;
    int targetIndex = selectModels; // Запоминаем индекс, чтобы он не сбился во время движения

    std::thread([ oldPosition, NewPosition, time, targetIndex]() {
        auto startTime = std::chrono::high_resolution_clock::now();

        while (true) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float elapsed = std::chrono::duration<float>(currentTime - startTime).count();

            float t = (time > 0.0f) ? glm::clamp(elapsed / time, 0.0f, 1.0f) : 1.0f;

            // Обновляем позицию
            scene.objects[targetIndex].position = glm::mix(oldPosition, NewPosition, t);

            if (t >= 1.0f) break;

            // Небольшая пауза (~60-120 обновлений в секунду), чтобы не грузить процессор
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
        }).detach();
}

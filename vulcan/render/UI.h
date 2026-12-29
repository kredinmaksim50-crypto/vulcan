#pragma once
#include "../../main.h"

inline std::string OpenFileDialog(const char* filter = "Все файлы (*.*)\0*.*\0Модели (*.obj;*.gltf)\0*.obj;*.gltf\0") {
    OPENFILENAMEA ofn;       // Структура настроек диалога
    char szFile[260] = { 0 }; // Буфер, куда запишется выбранный путь

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL; // Можно передать glfwGetWin32Window(window.handle), чтобы заблокировать главное окно пока открыт проводник
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = filter;
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    // Открываем проводник и ждем выбора пользователя
    if (GetOpenFileNameA(&ofn) == TRUE) {
        return std::string(ofn.lpstrFile); // Возвращаем путь в виде std::string
    }
    return ""; // Если пользователь нажал «Отмена» или закрыл окно
}

inline void UiUpdate()
{

    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // === FPS-счётчик ===
    static float fpsAccumTime = 0.0f;
    static int   fpsAccumFrames = 0;
    static float avgFps = 0.0f;

    float currentTime = (float)glfwGetTime();
    static float lastTime = currentTime;
    float deltaTime = currentTime - lastTime;
    lastTime = currentTime;

    fpsAccumTime += deltaTime;
    fpsAccumFrames++;

    if (fpsAccumTime >= 0.5f) {
        avgFps = (float)fpsAccumFrames / fpsAccumTime;
        fpsAccumTime = 0.0f;
        fpsAccumFrames = 0;
    }

    ImGui::Begin("Performance");
    ImGui::Text("Average FPS (0.5s): %.1f", avgFps);
    ImGui::Text("Frame time: %.3f ms", (avgFps > 0.0f) ? (1000.0f / avgFps) : 0.0f);
    ImGui::End();


    float distance = 5.0f;
    glm::vec3 a = camera.position + glm::normalize(camera.front) * distance;

    // Храним настройки материала между кадрами (static, чтобы значения не сбрасывались)
    static PBRMaterialInput currentMat{};
    static float spawnSize = 1.0f;
    static bool useCustomMaterial = true;

    // --- ОКНО 1: Настройка материала и параметров ---
    ImGui::Begin("Material Settings");

    ImGui::Checkbox("Use PBR Material", &useCustomMaterial);
    ImGui::DragFloat("Spawn Size", &spawnSize, 0.1f, 0.1f, 100.0f);
    ImGui::Separator();

    if (useCustomMaterial) {
        // 1. Слайдеры и палитра для числовых факторов
        ImGui::ColorEdit4("Base Color", &currentMat.baseColorFactor.x);
        ImGui::SliderFloat("Metallic", &currentMat.metallicFactor, 0.0f, 1.0f);
        ImGui::SliderFloat("Roughness", &currentMat.roughnessFactor, 0.0f, 1.0f);
        ImGui::SliderFloat("AO Factor", &currentMat.aoFactor, 0.0f, 1.0f);

        ImGui::Separator();
        ImGui::Text("Textures:");

        // Вспомогательная лямбда, чтобы не дублировать кнопки выбора файлов 4 раза
        auto textureSlot = [](const char* label, std::string& path) {
            ImGui::PushID(label);
            if (ImGui::Button("Browse")) {
                std::string selected = OpenFileDialog();
                if (!selected.empty()) path = selected;
            }
            ImGui::SameLine();
            if (ImGui::Button("X")) {
                path.clear(); // Очистить путь к текстуре
            }
            ImGui::SameLine();
            // Показываем либо имя файла, либо "None"
            std::string display = path.empty() ? "None" : path.substr(path.find_last_of("/\\") + 1);
            ImGui::Text("%s: %s", label, display.c_str());
            ImGui::PopID();
            };

        textureSlot("Albedo", currentMat.albedoPath);
        textureSlot("Normal", currentMat.normalPath);
        textureSlot("Met/Rough", currentMat.metallicRoughnessPath);
        textureSlot("AO", currentMat.aoPath);

        ImGui::Separator();
        if (ImGui::Button("Reset Material")) {
            currentMat = PBRMaterialInput{}; // Сброс к значениям по умолчанию
        }
    }
    ImGui::End();

    // --- ОКНО 2: Создание объектов ---
    ImGui::Begin("creater");
    ImGui::Text("Spawn primitives:");

    glm::vec3 rgbColor = glm::vec3(currentMat.baseColorFactor);

    if (ImGui::Button("create cube")) {
        if (useCustomMaterial) {
            scene.createCube(a.x, a.y, a.z, spawnSize, rgbColor, &currentMat);
        }
        else {
            scene.createCube(a.x, a.y, a.z);
        }
    }

    if (ImGui::Button("create sphere")) {
        if (useCustomMaterial) {
            scene.createSphere(a.x, a.y, a.z, spawnSize, rgbColor, &currentMat);
        }
        else {
            scene.createSphere(a.x, a.y, a.z);
        }
    }

    if (ImGui::Button("create plane")) {
        if (useCustomMaterial) {
            scene.createPlane(a.x, a.y, a.z, spawnSize, rgbColor, &currentMat);
        }
        else {
            scene.createPlane(a.x, a.y, a.z);
        }
    }

    ImGui::Separator();

    if (ImGui::Button("import model")) {
        std::string filePath = OpenFileDialog();
        if (!filePath.empty()) {
            scene.createMyModel(filePath, a.x, a.y, a.z);
        }
    }

    ImGui::End();

    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer[currentFrame]);
}
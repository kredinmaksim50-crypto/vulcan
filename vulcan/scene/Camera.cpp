#include "Camera.h"
#include <algorithm>

void CameraController::Update(Camera* camera, GLFWwindow* window, float deltaTime) {
    if (!camera || !window) return;

    // 1. Поворот мышью при зажатой ПКМ
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);

        if (camera->firstMouse) {
            camera->lastX = xpos;
            camera->lastY = ypos;
            camera->firstMouse = false;
        }

        float xoffset = static_cast<float>(xpos - camera->lastX) * camera->sensitivity;
        float yoffset = static_cast<float>(camera->lastY - ypos) * camera->sensitivity;

        camera->lastX = xpos;
        camera->lastY = ypos;

        camera->yaw += xoffset;
        camera->pitch = std::clamp(camera->pitch + yoffset, -89.0f, 89.0f);

        glm::vec3 direction;
        direction.x = cos(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
        direction.y = sin(glm::radians(camera->pitch));
        direction.z = sin(glm::radians(camera->yaw)) * cos(glm::radians(camera->pitch));
        camera->front = glm::normalize(direction);
    }
    else {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        camera->firstMouse = true;
    }

    // 2. Перемещение на WASD + Space / Shift
    float velocity = camera->speed * deltaTime;
    glm::vec3 right = glm::normalize(glm::cross(camera->front, camera->up));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera->position += camera->front * velocity;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera->position -= camera->front * velocity;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera->position -= right * velocity;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera->position += right * velocity;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera->position += camera->up * velocity;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camera->position -= camera->up * velocity;
}

glm::mat4 CameraController::GetViewProjection(const Camera* camera, float aspectRatio) {
    glm::mat4 view = glm::lookAt(camera->position, camera->position + camera->front, camera->up);
    glm::mat4 proj = glm::perspective(glm::radians(60.0f), aspectRatio, 0.1f, 100.0f);
    proj[1][1] *= -1; // Инверсия оси Y под Vulkan
    return proj * view;
}

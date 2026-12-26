#include <GLFW/glfw3.h>
#include "WindowCreate.h"

bool WindowCreate::Create(Window& window) {
    if (!glfwInit()) {
        return false;
    }

    // Обязательно отключаем OpenGL, так как будем использовать Vulkan
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    window.handle = glfwCreateWindow(window.width, window.height, window.title, nullptr, nullptr);
    if (!window.handle) {
        glfwTerminate();
        return false;
    }

    return true;
}

void WindowCreate::Destroy(Window& window) {
    if (window.handle != nullptr) {
        glfwDestroyWindow(window.handle);
        window.handle = nullptr;
    }
    glfwTerminate();
}

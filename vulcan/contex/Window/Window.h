#pragma once
#include <cstdint>

struct GLFWwindow;

struct Window {
    GLFWwindow* handle = nullptr;
    uint32_t width = 700;
    uint32_t height = 700;
    const char* title = "Vulkan Viewer";
};

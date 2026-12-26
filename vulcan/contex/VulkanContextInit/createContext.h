#pragma once
#include "../VulkanContextInit/createContext.h"
#include <GLFW/glfw3.h>
#include "../../VulkanContext.h"

struct GLFWwindow;

class CreateContext {
public:
    static bool Create(VulkanContext& ctx, GLFWwindow* window);

    static void Destroy(VulkanContext& ctx);
};

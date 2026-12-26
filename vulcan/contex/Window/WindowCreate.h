#pragma once
#include "Window.h"

class WindowCreate {
public:
    static bool Create(Window& window);
    static void Destroy(Window& window);
};

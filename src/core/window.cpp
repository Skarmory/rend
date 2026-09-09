#include "rend/core/window.h"

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <string>

using namespace rend;

Window::Window(uint32_t width, uint32_t height, const char* title)
{
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    _glfw_window = glfwCreateWindow(static_cast<int>(width), static_cast<int>(height), title, nullptr, nullptr);
    if (_glfw_window == nullptr)
    {
        std::string error_string = "Failed to create GLFW window";
        throw std::runtime_error(error_string);
    }

    _width = width;
    _height = height;
    set_title(_title);
}

Window::~Window(void)
{
    glfwDestroyWindow(static_cast<GLFWwindow*>(_glfw_window));
}

void* Window::get_handle(void) const
{
    return _glfw_window;
}

bool Window::should_close(void) const
{
    return glfwWindowShouldClose(static_cast<GLFWwindow*>(_glfw_window)) != 0;
}

void Window::resize(uint32_t width, uint32_t height)
{
    _width  = width;
    _height = height;
}

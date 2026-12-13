#include "Window.hpp"
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <stdexcept>

Window::Window(const char *title, int width, int height) {
    if (!glfwInit())
        throw std::runtime_error("glfw could not connect to a display");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    handle = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!handle) {
        glfwTerminate();
        throw std::runtime_error("could not create an opengl window");
    }
    glfwMakeContextCurrent(handle);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        glfwDestroyWindow(handle);
        glfwTerminate();
        throw std::runtime_error("could not load opengl");
    }
    glfwSwapInterval(1);
    glfwGetFramebufferSize(handle, &pixels.x, &pixels.y);
}

Window::~Window() {
    glfwDestroyWindow(handle);
    glfwTerminate();
}

bool Window::open() const { return !glfwWindowShouldClose(handle); }
void Window::close() { glfwSetWindowShouldClose(handle, GLFW_TRUE); }
bool Window::focused() const {
    return glfwGetWindowAttrib(handle, GLFW_FOCUSED);
}

void Window::poll() {
    glfwPollEvents();
    glfwGetFramebufferSize(handle, &pixels.x, &pixels.y);
}

void Window::present() {
    if (pixels.x > 0 && pixels.y > 0)
        glfwSwapBuffers(handle);
    else
        glfwWaitEventsTimeout(.05);
}

void Window::captureCursor(bool capture) {
    if (capture == captured)
        return;
    captured = capture;
    glfwSetInputMode(handle, GLFW_CURSOR,
                     capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

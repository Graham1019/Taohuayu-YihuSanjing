#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>

#include <iostream>

namespace {
constexpr int INITIAL_WINDOW_WIDTH = 1280;
constexpr int INITIAL_WINDOW_HEIGHT = 720;

struct WindowState {
    glm::ivec2 framebufferSize{0, 0};
};

void errorCallback(int code, const char* description)
{
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* state = static_cast<WindowState*>(glfwGetWindowUserPointer(window));
    // Retina 的逻辑窗口尺寸不等于像素尺寸；后续投影也应读取这里的尺寸。
    state->framebufferSize = {width, height};
    glViewport(0, 0, width, height);
    std::cout << "Framebuffer resized: " << width << " x " << height << std::endl;
}

void printGlString(const char* label, GLenum name)
{
    const auto* value = glGetString(name);
    std::cout << label << ": "
              << (value ? reinterpret_cast<const char*>(value) : "Unavailable")
              << std::endl;
}
} // namespace

int main()
{
    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        glfwTerminate();
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, "CG Homework 1", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return 1;
    }

    // 必须先让上下文成为当前上下文，才能通过 GLFW 加载 OpenGL 函数。
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    if (!GLAD_GL_VERSION_3_3) {
        std::cerr << "OpenGL 3.3 is not available\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    WindowState state;
    glfwSetWindowUserPointer(window, &state);
    glfwGetFramebufferSize(window, &state.framebufferSize.x, &state.framebufferSize.y);
    glViewport(0, 0, state.framebufferSize.x, state.framebufferSize.y);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);

    printGlString("OpenGL Vendor", GL_VENDOR);
    printGlString("OpenGL Renderer", GL_RENDERER);
    printGlString("OpenGL Version", GL_VERSION);
    printGlString("GLSL Version", GL_SHADING_LANGUAGE_VERSION);
    int windowWidth = 0;
    int windowHeight = 0;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    std::cout << "Window size: " << windowWidth << " x " << windowHeight << std::endl;
    std::cout << "Framebuffer size: " << state.framebufferSize.x << " x "
              << state.framebufferSize.y << std::endl;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        if (glfwWindowShouldClose(window)) {
            break;
        }
        // 最小化可能产生零尺寸 framebuffer，此时暂停绘制，避免后续投影除零。
        if (state.framebufferSize.x == 0 || state.framebufferSize.y == 0) {
            glfwWaitEvents();
            continue;
        }
        glClearColor(0.12f, 0.20f, 0.28f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "Window closed. GLFW terminated." << std::endl;
    return 0;
}

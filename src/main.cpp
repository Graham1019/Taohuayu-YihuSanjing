#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"
#include "Camera.h"
#include "Ground.h"
#include "Picking.h"
#include "Model.h"
#include "SphereMesh.h"
#include "Texture2D.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <stdexcept>

#include <iostream>

namespace {
constexpr int INITIAL_WINDOW_WIDTH = 1280;
constexpr int INITIAL_WINDOW_HEIGHT = 720;
constexpr float NEAR_PLANE = 0.1f;
constexpr float FAR_PLANE = 100.0f;
constexpr float TREE_TARGET_HEIGHT = 6.0f;
constexpr float MAX_INTERACTIVE_DELTA_TIME = 0.1f;
constexpr std::size_t GRASS_TEXTURE_COUNT = 3;
constexpr double DOUBLE_CLICK_TIME = 0.30;
constexpr double DOUBLE_CLICK_DISTANCE = 8.0;

struct WindowState {
    glm::ivec2 framebufferSize{0, 0};
    Camera camera;
    std::size_t selectedGrassTexture = 0;
    std::array<bool, GRASS_TEXTURE_COUNT> previousGrassKeyPressed{};
    bool firstLeftClick = false;
    double firstClickTime = 0.0;
    glm::dvec2 firstClickCursor{0.0};
    bool pendingGroundPick = false;
    glm::dvec2 pendingCursor{0.0};
    bool rightDragging = false;
    double previousMouseX = 0.0;
    double previousMouseY = 0.0;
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

void mouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
    auto& state = *static_cast<WindowState*>(glfwGetWindowUserPointer(window));
    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        state.rightDragging = (action == GLFW_PRESS);
        // 重新按下时更新起点，避免自由鼠标移动造成旋转跳变。
        glfwGetCursorPos(window, &state.previousMouseX, &state.previousMouseY);
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        glm::dvec2 cursor;
        glfwGetCursorPos(window, &cursor.x, &cursor.y);
        const double now = glfwGetTime();
        if (state.firstLeftClick && now - state.firstClickTime <= DOUBLE_CLICK_TIME &&
            glm::distance(cursor, state.firstClickCursor) <= DOUBLE_CLICK_DISTANCE) {
            state.pendingGroundPick = true;
            state.pendingCursor = cursor;
            // 消耗这两个按下事件，第三次点击不能与第二次重叠配对。
            state.firstLeftClick = false;
        } else {
            state.firstLeftClick = true;
            state.firstClickTime = now;
            state.firstClickCursor = cursor;
        }
    }
}

void cursorPositionCallback(GLFWwindow* window, double x, double y)
{
    auto& state = *static_cast<WindowState*>(glfwGetWindowUserPointer(window));
    if (state.rightDragging) {
        state.camera.ProcessMouseMovement(static_cast<float>(x - state.previousMouseX),
                                          static_cast<float>(state.previousMouseY - y));
    }
    state.previousMouseX = x;
    state.previousMouseY = y;
}

void scrollCallback(GLFWwindow* window, double, double yOffset)
{
    auto& state = *static_cast<WindowState*>(glfwGetWindowUserPointer(window));
    state.camera.ProcessMouseScroll(static_cast<float>(yOffset));
}

void focusCallback(GLFWwindow* window, int focused)
{
    if (!focused) {
        auto& state = *static_cast<WindowState*>(glfwGetWindowUserPointer(window));
        state.rightDragging = false;
        state.firstLeftClick = false;
        state.pendingGroundPick = false;
    }
}

void processInput(GLFWwindow* window, WindowState& state, float deltaTime)
{
    auto& camera = state.camera;
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::Forward, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::Backward, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::Left, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::Right, deltaTime);

    // Stage 2A 临时验证键：仅在松开→按下的边沿更新，不重复加载纹理。
    constexpr std::array<int, GRASS_TEXTURE_COUNT> keys{GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3};
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const bool pressed = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        if (pressed && !state.previousGrassKeyPressed[i] && state.selectedGrassTexture != i) {
            state.selectedGrassTexture = i;
            std::cout << "Grass texture selected: " << i + 1 << std::endl;
        }
        state.previousGrassKeyPressed[i] = pressed;
    }
}

void processGroundPick(GLFWwindow* window, WindowState& state,
                       const glm::mat4& projection, const glm::mat4& view)
{
    if (!state.pendingGroundPick) return;
    state.pendingGroundPick = false;
    glm::ivec2 windowSize;
    glfwGetWindowSize(window, &windowSize.x, &windowSize.y);
    const auto ray = Picking::worldRay(state.pendingCursor, windowSize, projection, view,
                                      state.camera.GetPosition());
    const auto hit = ray ? Picking::groundHit(*ray, Ground::HALF_SIZE) : std::nullopt;
    if (hit) {
        state.selectedGrassTexture = (state.selectedGrassTexture + 1) % GRASS_TEXTURE_COUNT;
        std::cout << "Ground double-click hit: (" << hit->x << ", 0, " << hit->z
                  << "), grass texture: " << state.selectedGrassTexture + 1 << std::endl;
    } else {
        std::cout << "Ground double-click missed." << std::endl;
    }
}

void printGlString(const char* label, GLenum name)
{
    const auto* value = glGetString(name);
    std::cout << label << ": "
              << (value ? reinterpret_cast<const char*>(value) : "Unavailable")
              << std::endl;
}
} // namespace

int main(int argc, char* argv[])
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
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetWindowFocusCallback(window, focusCallback);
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

    int exitCode = 0;
    try {
        if (argc < 1 || !argv[0] || !*argv[0])
            throw std::runtime_error("Executable path is unavailable");
        // 以带路径的 argv[0] 定位可执行文件；支持相对或绝对启动路径。
        const auto executableDirectory = std::filesystem::canonical(argv[0]).parent_path();
        const auto assetRoot = executableDirectory / "assets";
        Shader groundShader(assetRoot / "shaders/ground.vert", assetRoot / "shaders/ground.frag");
        Shader skyShader(assetRoot / "shaders/sky.vert", assetRoot / "shaders/sky.frag");
        Texture2D skyTexture(assetRoot / "textures/sky/sky_panorama.jpg");
        skyShader.use();
        skyShader.setInt("skyTexture", 0);
        const auto grassRoot = assetRoot / "textures/grass";
        const std::array<Texture2D, GRASS_TEXTURE_COUNT> grassTextures{
            Texture2D(grassRoot / "grass_01.jpg", GL_REPEAT, GL_REPEAT),
            Texture2D(grassRoot / "grass_02.jpg", GL_REPEAT, GL_REPEAT),
            Texture2D(grassRoot / "grass_03.jpg", GL_REPEAT, GL_REPEAT)
        };
        groundShader.use();
        groundShader.setInt("groundTexture", 0);
        SphereMesh skySphere;
        Ground ground;
        Shader treeShader(assetRoot / "shaders/tree.vert", assetRoot / "shaders/tree.frag");
        Model tree(assetRoot / "models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb");
        const float treeScale = TREE_TARGET_HEIGHT / tree.size().y;
        const auto treeMin = tree.boundsMin();
        const auto treeMax = tree.boundsMax();
        // M=T*S：缩放后水平居中，AABB 底部落在 y=0；不修改导入顶点。
        const glm::vec3 treeTranslation(-treeScale * (treeMin.x + treeMax.x) * 0.5f,
                                       -treeScale * treeMin.y,
                                       -treeScale * (treeMin.z + treeMax.z) * 0.5f);
        const auto treeModel = glm::translate(glm::mat4(1), treeTranslation)
                             * glm::scale(glm::mat4(1), glm::vec3(treeScale));
        std::cout << "Tree transform: target height=" << TREE_TARGET_HEIGHT << ", scale=" << treeScale
                  << ", translation=(" << treeTranslation.x << ", " << treeTranslation.y
                  << ", " << treeTranslation.z << ')' << std::endl;
        treeShader.use();
        treeShader.setVec3("barkColor", {0.34f, 0.25f, 0.18f});
        treeShader.setVec3("lightDirection", {-0.5f, -1.0f, -0.3f});
        std::cout << "Ground shader loaded. Ground ready." << std::endl;
        std::cout << "Grass texture selected: " << state.selectedGrassTexture + 1 << std::endl;
        const glm::mat4 model(1.0f);
        double lastTime = glfwGetTime();

        while (!glfwWindowShouldClose(window)) {
            const double currentTime = glfwGetTime();
            const float deltaTime = static_cast<float>(currentTime - lastTime);
            lastTime = currentTime;
            // 保留真实帧间隔，仅限制交互步长，避免长暂停后相机突然远移。
            const float interactiveDeltaTime = std::min(deltaTime, MAX_INTERACTIVE_DELTA_TIME);
            processInput(window, state, interactiveDeltaTime);
            if (glfwWindowShouldClose(window)) break;

            if (state.framebufferSize.x <= 0 || state.framebufferSize.y <= 0) {
                state.pendingGroundPick = false;
                glfwWaitEvents();
                lastTime = glfwGetTime();
                continue;
            }
            glClearColor(0.12f, 0.20f, 0.28f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            const float aspect = static_cast<float>(state.framebufferSize.x)
                                 / static_cast<float>(state.framebufferSize.y);
            const auto projection = glm::perspective(glm::radians(state.camera.GetZoom()),
                                                     aspect, NEAR_PLANE, FAR_PLANE);
            const auto view = state.camera.GetViewMatrix();
            // 拾取直接复用本帧地面绘制矩阵，不使用去掉平移的 skyView。
            processGroundPick(window, state, projection, view);
            // 球体随相机平移：保留旋转，去掉观察矩阵的平移部分。
            const glm::mat4 skyView = glm::mat4(glm::mat3(view));
            skyShader.use();
            skyShader.setMat4("view", skyView);
            skyShader.setMat4("projection", projection);

            // 使用纹理单元 0；保存其原绑定及当前活动单元，绘制后恢复。
            GLint previousActiveTexture = GL_TEXTURE0;
            GLint previousTextureBinding = 0;
            glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
            glActiveTexture(GL_TEXTURE0);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTextureBinding);
            skyTexture.bind(0);

            // 保存并恢复天空绘制涉及的状态，Ground 不继承天空的状态变更。
            GLboolean previousDepthWrite = GL_TRUE;
            glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthWrite);
            const GLboolean previousCulling = glIsEnabled(GL_CULL_FACE);
            GLint previousCullMode = GL_BACK;
            GLint previousFrontFace = GL_CCW;
            glGetIntegerv(GL_CULL_FACE_MODE, &previousCullMode);
            glGetIntegerv(GL_FRONT_FACE, &previousFrontFace);
            glDepthMask(GL_FALSE);
            glEnable(GL_CULL_FACE);
            glCullFace(GL_BACK);
            glFrontFace(GL_CCW);
            skySphere.draw();
            glDepthMask(previousDepthWrite);
            glCullFace(static_cast<GLenum>(previousCullMode));
            glFrontFace(static_cast<GLenum>(previousFrontFace));
            if (!previousCulling) glDisable(GL_CULL_FACE);
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTextureBinding));
            glActiveTexture(static_cast<GLenum>(previousActiveTexture));

            groundShader.use();
            groundShader.setMat4("model", model);
            groundShader.setMat4("view", view);
            groundShader.setMat4("projection", projection);
            // 与天空一致：地面使用单元 0，绘制后恢复绑定及活动单元。
            GLint groundPreviousActiveTexture = GL_TEXTURE0;
            GLint groundPreviousTextureBinding = 0;
            glGetIntegerv(GL_ACTIVE_TEXTURE, &groundPreviousActiveTexture);
            glActiveTexture(GL_TEXTURE0);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &groundPreviousTextureBinding);
            grassTextures[state.selectedGrassTexture].bind(0);
            ground.draw();
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(groundPreviousTextureBinding));
            glActiveTexture(static_cast<GLenum>(groundPreviousActiveTexture));
            treeShader.use();
            treeShader.setMat4("model", treeModel);
            treeShader.setMat4("view", view);
            treeShader.setMat4("projection", projection);
            tree.draw();
            glfwSwapBuffers(window);
            glfwPollEvents();
        }
        // texture / sphere / ground / shaders 在这里析构，此时 OpenGL 上下文仍有效。
    } catch (const std::exception& error) {
        std::cerr << "Scene initialization/rendering failed: " << error.what() << std::endl;
        exitCode = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "Window closed. GLFW terminated." << std::endl;
    return exitCode;
}

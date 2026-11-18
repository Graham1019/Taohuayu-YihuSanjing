#include "RenderCounters.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"
#include "Camera.h"
#include "Terrain.h"
#include "Picking.h"
#include "Model.h"
#include "AnchorAuthoring.h"
#include "AuthoringInput.h"
#include "BudRenderer.h"
#include "FlowerRenderer.h"
#include "ForestRenderer.h"
#include <fstream>
#include "SphereMesh.h"
#include "Texture2D.h"
#include "PerformanceStats.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <stdexcept>

#include <iostream>

namespace {
constexpr int INITIAL_WINDOW_WIDTH = 1280;
constexpr int INITIAL_WINDOW_HEIGHT = 720;
constexpr float NEAR_PLANE = 0.1f;
constexpr float FAR_PLANE = 450.0f;
constexpr float TREE_TARGET_HEIGHT = 6.0f;
constexpr float MAX_INTERACTIVE_DELTA_TIME = 0.1f;
constexpr std::size_t GRASS_TEXTURE_COUNT = 3;
const glm::vec3 SCENE_LIGHT_DIRECTION{-0.5f, -1.0f, -0.3f};

struct WindowState {
    glm::ivec2 framebufferSize{0, 0};
    Camera camera;
    std::size_t selectedGrassTexture = 0;
    std::array<bool, GRASS_TEXTURE_COUNT> previousGrassKeyPressed{};
    AuthoringInput authoringInput;
    bool staticBudsVisible = true;
    bool flowerPreview = false;
    bool forestEnabled=true,windEnabled=true,petalsEnabled=true;
    BudAnimation* budAnimation = nullptr;
    FlowerAnimation* flowerAnimation = nullptr;
    bool animationFocused = true;
    bool resetAnimationDelta = false;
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
        state.authoringInput.record({AuthoringEvent::Type::LeftPress, cursor, glfwGetTime()});
    }
}

void keyCallback(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS) return; // GLFW_REPEAT 不重复触发编辑。
    auto& state = *static_cast<WindowState*>(glfwGetWindowUserPointer(window));
    if (key == GLFW_KEY_SPACE || key == GLFW_KEY_R) {
        if (state.budAnimation) {
            if (key == GLFW_KEY_R) {
                state.budAnimation->restart();state.flowerAnimation->restart();state.flowerPreview=false;
            } else if(state.flowerAnimation->state()==FlowerAnimation::State::Blooming||state.flowerAnimation->state()==FlowerAnimation::State::Paused) state.flowerAnimation->togglePause();
            else state.budAnimation->togglePause();
            state.resetAnimationDelta = true; // 控制事件后的首帧不补算旧时间。
        }
    } else if (key == GLFW_KEY_K) {
        state.windEnabled=!state.windEnabled;
    } else if (key == GLFW_KEY_L) {
        state.petalsEnabled=!state.petalsEnabled;
    } else if (key == GLFW_KEY_T) {
        state.forestEnabled=!state.forestEnabled;
    } else if (key == GLFW_KEY_G) {
        state.staticBudsVisible=!state.staticBudsVisible;
        std::cout<<"Static Buds "<<(state.staticBudsVisible?"ON":"OFF")<<std::endl;
    } else if (key == GLFW_KEY_P) {
        state.flowerPreview=!state.flowerPreview;state.resetAnimationDelta=true;
        std::cout<<"M3 static flower preview "<<(state.flowerPreview?"ON":"OFF")<<std::endl;
    } else if (key == GLFW_KEY_B) {
        if(state.flowerAnimation) std::cout<<(state.flowerAnimation->start()?"Bloom started":"Bloom already in progress")<<std::endl;
        state.resetAnimationDelta=true;
    } else if (key == GLFW_KEY_H) {
        state.authoringInput.record({AuthoringEvent::Type::ToggleDebug});
    } else if (key == GLFW_KEY_Q || key == GLFW_KEY_E || key == GLFW_KEY_F ||
               key == GLFW_KEY_BACKSPACE || key == GLFW_KEY_ENTER ||
               key == GLFW_KEY_LEFT_BRACKET || key == GLFW_KEY_RIGHT_BRACKET) {
        state.authoringInput.record({AuthoringEvent::Type::EditKey, {0,0}, 0, key});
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
    auto& state = *static_cast<WindowState*>(glfwGetWindowUserPointer(window));
    if (!focused) state.rightDragging = false;
    state.animationFocused = focused != 0;
    state.resetAnimationDelta = true;
    state.authoringInput.record({focused ? AuthoringEvent::Type::FocusGained : AuthoringEvent::Type::FocusLost});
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

void processGroundPick(GLFWwindow* window, WindowState& state, glm::dvec2 cursor,
                       const glm::mat4& projection, const glm::mat4& view, const TerrainMesh& terrainMesh)
{
    glm::ivec2 windowSize;
    glfwGetWindowSize(window, &windowSize.x, &windowSize.y);
    const auto ray = Picking::worldRay(cursor, windowSize, projection, view,
                                      state.camera.GetPosition());
    const auto hit = ray ? terrainMesh.rayHit(ray->origin, ray->direction) : std::nullopt;
    if (hit) {
        state.selectedGrassTexture = (state.selectedGrassTexture + 1) % GRASS_TEXTURE_COUNT;
        std::cout << "Ground double-click hit: (" << hit->x << ", " << hit->y << ", " << hit->z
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
        INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, "CG Homework 2", nullptr, nullptr);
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
    glfwSetKeyCallback(window, keyCallback);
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
        bool performanceEnabled=false,forestDense=true,budsOnly=false,unattendedEvidence=false;
        std::string m3View, capturePath,lateCapture;
        double previewSeconds=0;
        bool m4Autostart=false,m4Started=false;std::string m4CaptureDir;double m4Clock=0;unsigned m4Capture=0;
        std::array<double,6> captureTimes{0,.15,2,4,6,8.5};
        for(int i=1;i<argc;++i) {
            if(std::string(argv[i])=="--m4-autostart") m4Autostart=true;
            else if(std::string(argv[i])=="--m5-late-capture" && i+1<argc) lateCapture=argv[++i];
            else if(std::string(argv[i])=="--m4-captures" && i+1<argc) m4CaptureDir=argv[++i];
            else if(std::string(argv[i])=="--m51-evidence") unattendedEvidence=true;
            else if(std::string(argv[i])=="--m51-buds") budsOnly=true;
            else if(std::string(argv[i])=="--grass" && i+1<argc) {
                const std::string choice=argv[++i];
                if(choice!="1" && choice!="2" && choice!="3")
                    throw std::runtime_error("--grass expects 1, 2 or 3");
                state.selectedGrassTexture=choice.front()-'1';
            }
            else if(std::string(argv[i])=="--single-tree") state.forestEnabled=false;
            else if(std::string(argv[i])=="--no-ambient") {state.windEnabled=false;state.petalsEnabled=false;}
            else if(std::string(argv[i])=="--forest-sparse") forestDense=false;
            else if(std::string(argv[i])=="--forest-dense") forestDense=true;
            else if(std::string(argv[i])=="--performance") performanceEnabled=true;
            else if(std::string(argv[i])=="--m3-view" && i+1<argc) m3View=argv[++i];
            else if(std::string(argv[i])=="--m3-capture" && i+1<argc) capturePath=argv[++i];
            else if(std::string(argv[i])=="--m3-seconds" && i+1<argc) previewSeconds=std::stod(argv[++i]);
            else throw std::runtime_error("Unknown argument: "+std::string(argv[i]));
        }
        if(!m3View.empty() && m3View!="front" && m3View!="side" && m3View!="leaf" && m3View!="forest-hero" && m3View!="forest-legacy" && m3View!="forest" && m3View!="twig" && m3View!="cluster" && m3View!="scene") throw std::runtime_error("Invalid M3 view");
        state.flowerPreview=!m3View.empty()&&!m4Autostart&&!budsOnly;
        if(!m4CaptureDir.empty()) std::filesystem::create_directories(m4CaptureDir);
        if(m4Autostart&&m3View!="scene"&&m3View!="forest"&&m3View!="forest-hero"&&m3View!="forest-legacy") captureTimes={0,.15,.55,1.1,1.65,8.5};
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
        groundShader.setInt("hillTexture", 1);
        groundShader.setInt("sparseTexture", 2);
        groundShader.setVec3("lightDirection", SCENE_LIGHT_DIRECTION);
        SphereMesh skySphere;
        const HeightField heightField;
        const TerrainMesh terrainMesh(heightField);
        Terrain ground(terrainMesh);
        Shader treeShader(assetRoot / "shaders/tree.vert", assetRoot / "shaders/tree.frag");
        Model tree(assetRoot / "models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb");
        const float treeScale = TREE_TARGET_HEIGHT / tree.size().y;
        const auto treeMin = tree.boundsMin();
        const auto treeMax = tree.boundsMax();
        // M=T*S：缩放后水平居中，AABB 底部落在 heightAt(0,0)；不修改导入顶点。
        const glm::vec3 treeTranslation(-treeScale * (treeMin.x + treeMax.x) * 0.5f,
                                       heightField.heightAt(0, 0).value() - treeScale * treeMin.y,
                                       -treeScale * (treeMin.z + treeMax.z) * 0.5f);
        const auto treeModel = glm::translate(glm::mat4(1), treeTranslation)
                             * glm::scale(glm::mat4(1), glm::vec3(treeScale));
        std::cout << "Tree transform: target height=" << TREE_TARGET_HEIGHT << ", scale=" << treeScale
                  << ", translation=(" << treeTranslation.x << ", " << treeTranslation.y
                  << ", " << treeTranslation.z << ')' << std::endl;
        const auto persistentAnchors=BudAnchors::load(assetRoot/"config/tree_anchors.txt",tree.surfaceMeshes());
        AnchorAuthoring anchorAuthoring(tree, treeModel, TREE_TARGET_HEIGHT, assetRoot, persistentAnchors);
        BudRenderer buds(persistentAnchors,treeModel,assetRoot/"shaders",15); // 原始 ID 1–15；不跟随作者临时候选。
        FlowerRenderer flowers(assetRoot/"shaders");
        flowers.updatePlacement(persistentAnchors,treeModel);
        auto trees=generateForest(heightField,treeModel);
        std::vector<glm::vec3> crown;
        for(const auto& mesh:tree.surfaceMeshes())for(const auto& v:mesh.vertices)
            if(v.position.y>treeMin.y+.45f*tree.size().y)crown.push_back(v.position);
        orientForest(trees,treeModel,crown);
        for(const auto& t:trees)std::cout<<"M5.1 tree "<<t.id<<" yaw="<<t.yaw<<std::endl;
        ForestRenderer forest(std::move(trees));
        FallingPetalSystem falling;double windTime=0,previousBloomTime=0;
        std::vector<PetalSource> petalSources;petalSources.reserve(90);
        FlowerAnimation bloom;state.flowerAnimation=&bloom;
        BudAnimation animation;
        state.budAnimation = &animation;
        treeShader.use();
        treeShader.setVec3("barkColor", {0.34f, 0.25f, 0.18f});
        treeShader.setVec3("lightDirection", SCENE_LIGHT_DIRECTION);
        std::cout << "Ground shader loaded. Ground ready." << std::endl;
        std::cout << "Grass texture selected: " << state.selectedGrassTexture + 1 << std::endl;
        const glm::mat4 model(1.0f);
        PerformanceStats performance(performanceEnabled);
        PerformanceStats beforeBloom(performanceEnabled,"M4 before"),duringBloom(performanceEnabled,"M4 during"),afterBloom(performanceEnabled,"M4 after");
        double lastTime = glfwGetTime();
        const double previewStart=lastTime;
        unsigned previewFrames=0;

        while (!glfwWindowShouldClose(window)) {
            const double currentTime = glfwGetTime();
            const double rawFrameSeconds = currentTime - lastTime;
            const float deltaTime = static_cast<float>(rawFrameSeconds);
            lastTime = currentTime;
            // 保留真实帧间隔，仅限制交互步长，避免长暂停后相机突然远移。
            const float interactiveDeltaTime = std::min(deltaTime, MAX_INTERACTIVE_DELTA_TIME);
            processInput(window, state, interactiveDeltaTime);
            if (glfwWindowShouldClose(window)) break;

            const bool drawable = state.framebufferSize.x > 0 && state.framebufferSize.y > 0;
            const bool sampleActive=state.animationFocused&&drawable&&!state.resetAnimationDelta&&!glfwGetWindowAttrib(window,GLFW_ICONIFIED);
            performance.record(rawFrameSeconds,sampleActive);
            if(!state.flowerPreview) {
                if(bloom.state()==FlowerAnimation::State::Idle) beforeBloom.record(rawFrameSeconds,sampleActive);
                else if(bloom.state()==FlowerAnimation::State::Blooming) duringBloom.record(rawFrameSeconds,sampleActive);
                else if(bloom.state()==FlowerAnimation::State::Finished) afterBloom.record(rawFrameSeconds,sampleActive);
            }
            animation.advance(state.resetAnimationDelta ? 0.0 : static_cast<double>(deltaTime),
                              (state.animationFocused||unattendedEvidence) && drawable);
            const bool bloomActive=(state.animationFocused||unattendedEvidence)&&drawable&&!glfwGetWindowAttrib(window,GLFW_ICONIFIED)&&!state.flowerPreview;
            const double bloomDt=state.resetAnimationDelta?0:rawFrameSeconds;
            if(m4Autostart&&bloomActive) {
                m4Clock+=std::min(bloomDt,.1);
                if(m4Clock>=2&&!m4Started && (m4CaptureDir.empty() || m4Capture>0)) {
                    m4Started=true;
                    if(bloom.state()==FlowerAnimation::State::Idle) bloom.start();
                }
            }
            bloom.advance(bloomDt,bloomActive);
            if(bloom.time()<previousBloomTime||bloom.state()==FlowerAnimation::State::Idle) falling.reset();
            previousBloomTime=bloom.time();
            bool ambientActive=sampleActive&&bloom.state()!=FlowerAnimation::State::Paused;
            if(ambientActive)windTime+=std::clamp(bloomDt,0.0,.1);
            flowers.setWind(windTime,state.windEnabled);
            if(ambientActive&&state.petalsEnabled&&!state.flowerPreview){
                petalSources.clear();
                for(const auto& t:forest.trees())if(t.id==0||state.forestEnabled){
                    auto local=forestBloom(bloom,t.id);
                    for(const auto& f:flowers.instances())petalSources.push_back({t.id,f.id,glm::vec3(t.relative*f.root*petalTransform(f.petals[0],f.petals[0].openAngle)*glm::vec4(0,.01942f,.6f,1)),local.flowerProgress(f.id)});
                }
                falling.advance(bloomDt,windTime,heightField,petalSources);
            }
            state.resetAnimationDelta = false;
            const auto projection = drawable
                ? glm::perspective(glm::radians(m3View=="forest"||m3View=="forest-hero"||m3View=="forest-legacy"?45.f:state.camera.GetZoom()),
                    static_cast<float>(state.framebufferSize.x)/state.framebufferSize.y, NEAR_PLANE, FAR_PLANE)
                : glm::mat4(1);
            auto view = state.camera.GetViewMatrix();
            if(m3View=="scene") view=glm::lookAt(glm::vec3(8,5,13),glm::vec3(0,3,0),glm::vec3(0,1,0));
            if(m3View=="forest-legacy") view=glm::lookAt(glm::vec3(29,17,38),glm::vec3(0,3,-12),glm::vec3(0,1,0));
            if(m3View=="forest"||m3View=="forest-hero") {
                auto camera=frameForest(forest.trees(),treeMin,treeMax,static_cast<float>(state.framebufferSize.x)/std::max(1,state.framebufferSize.y),m3View=="forest-hero");
                view=glm::lookAt(camera.eye,camera.target,glm::vec3(0,1,0));
            }
            if(!m3View.empty() && m3View!="scene" && m3View!="forest" && m3View!="forest-hero" && m3View!="forest-legacy") {
                const auto& f=m3View=="twig"?flowers.clusters().flowers.at(0).flower:flowers.instances().at(m4Autostart?4:0);
                const glm::vec3 targetLocal=m3View=="leaf"?glm::vec3(f.leaf*glm::vec4(0,0,.5,1)):(m3View=="twig"?glm::vec3(0,-.08f,0):glm::vec3(0,.012f,0));
                const glm::vec3 eyeOffset=m3View=="leaf"?glm::vec3(0,-.32f,.05f):(m3View=="side"?glm::vec3(.36f,.16f,.36f):(m3View=="twig"?glm::vec3(.26f,.13f,.25f):(m3View=="cluster"?glm::vec3(0,1.8f,.35f):glm::vec3(0,.53f,.08f))));
                auto target=glm::vec3(f.root*glm::vec4(targetLocal,1));
                auto eye=glm::vec3(f.root*glm::vec4(targetLocal+eyeOffset,1));
                view=glm::lookAt(eye,target,glm::mat3(f.root)*glm::vec3(0,0,-1));
            }
            // 一条队列：点击、编辑和切换按 GLFW 回调收到的顺序消费。
            state.authoringInput.consume(
                [&](glm::dvec2 cursor, bool treePick) {
                    if (!treePick) { processGroundPick(window,state,cursor,projection,view,terrainMesh); return; }
                    glm::ivec2 size;
                    glfwGetWindowSize(window,&size.x,&size.y);
                    const auto ray=Picking::worldRay(cursor,size,projection,view,state.camera.GetPosition());
                    if (ray) anchorAuthoring.pick(*ray);
                },
                [&](int key) { anchorAuthoring.key(key); },
                [](bool enabled) { std::cout<<"Anchor Debug "<<(enabled?"ON":"OFF")<<std::endl; },
                drawable);
            if (!drawable) {
                glfwWaitEvents();
                lastTime=glfwGetTime();
                continue;
            }
            glClearColor(0.12f,0.20f,0.28f,1.0f);
            RenderCounters::reset();
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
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
            // Ground owns units 0/1/2 only during this draw; restore every binding.
            GLint groundPreviousActiveTexture = GL_TEXTURE0;
            std::array<GLint, 3> groundPreviousBindings{};
            glGetIntegerv(GL_ACTIVE_TEXTURE, &groundPreviousActiveTexture);
            for (unsigned int unit = 0; unit < groundPreviousBindings.size(); ++unit) {
                glActiveTexture(GL_TEXTURE0 + unit);
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &groundPreviousBindings[unit]);
            }
            grassTextures[state.selectedGrassTexture].bind(0);
            grassTextures[0].bind(1); // Leafy Grass: darker hill vegetation.
            grassTextures[1].bind(2); // Sparse Grass: exposed soil / high slopes.
            ground.draw();
            for (unsigned int unit = 0; unit < groundPreviousBindings.size(); ++unit) {
                glActiveTexture(GL_TEXTURE0 + unit);
                glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(groundPreviousBindings[unit]));
            }
            glActiveTexture(static_cast<GLenum>(groundPreviousActiveTexture));
            treeShader.use();
            treeShader.setVec3("barkColor", {0.34f, 0.25f, 0.18f});
            treeShader.setMat4("model", treeModel);
            treeShader.setMat4("view", view);
            treeShader.setMat4("projection", projection);
            tree.draw();
            if (state.flowerPreview) flowers.draw(view,projection,SCENE_LIGHT_DIRECTION);
            else {
                auto mask=bloom.budMask();
                if(state.staticBudsVisible) buds.draw(view,projection,animation,&mask);
                flowers.draw(view,projection,SCENE_LIGHT_DIRECTION,&bloom);
            }
            if (state.authoringInput.debugEnabled()) anchorAuthoring.draw(view, projection);
            ++previewFrames;
            if(state.forestEnabled) forest.draw(tree,treeShader,flowers,view,projection,SCENE_LIGHT_DIRECTION,state.flowerPreview?nullptr:&bloom,forestDense,buds,animation,state.staticBudsVisible);
            if(state.petalsEnabled&&!state.flowerPreview) flowers.drawFalling(falling,view,projection,SCENE_LIGHT_DIRECTION);
            const bool late=!lateCapture.empty()&&m4Clock>=20;
            if(late){capturePath=lateCapture;lateCapture.clear();}
            bool stageCapture=false;
            if(!m4CaptureDir.empty() && m4Capture<captureTimes.size()) {
                if(m4Capture==0) stageCapture=previewFrames==30;
                else if(m3View=="twig" && m4Autostart && m4Capture<5) {
                    // Use the same parent schedule and child delay as the rendered flower.
                    constexpr std::array<float,4> phases{.10f,.35f,.60f,.85f};
                    stageCapture=clusterProgress(flowers.clusters().flowers.at(0),bloom)>=phases[m4Capture-1];
                } else if(m3View=="twig" && m4Autostart) {
                    stageCapture=bloom.state()==FlowerAnimation::State::Finished;
                } else {
                    stageCapture=bloom.time()>=std::min(captureTimes[m4Capture],bloom.duration());
                }
            }
            if(stageCapture) {
                if(m3View=="twig") {
                    const auto& target=flowers.clusters().flowers.at(0);
                    std::cout<<"Twig stage "<<m4Capture<<" parent="<<target.parentAnchorId
                             <<" delay="<<target.delay<<" bloomTime="<<bloom.time()
                             <<" progress="<<clusterProgress(target,bloom)<<std::endl;
                }
                capturePath=m4CaptureDir+"/stage-"+std::to_string(m4Capture++)+".ppm";
            }
            const bool budCapture=budsOnly&&!capturePath.empty()&&currentTime-previewStart>=7;
            if(budCapture || late || stageCapture || (!budsOnly&&!capturePath.empty() && m4CaptureDir.empty() && previewFrames==30)) {
                const int w=state.framebufferSize.x,h=state.framebufferSize.y;
                std::vector<unsigned char> pixels(static_cast<size_t>(w)*h*3);
                GLint packing;glGetIntegerv(GL_PACK_ALIGNMENT,&packing);glPixelStorei(GL_PACK_ALIGNMENT,1);
                glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());glPixelStorei(GL_PACK_ALIGNMENT,packing);
                std::ofstream out(capturePath,std::ios::binary);out<<"P6\n"<<w<<" "<<h<<"\n255\n";
                for(int row=h-1;row>=0;--row) out.write(reinterpret_cast<const char*>(pixels.data()+static_cast<size_t>(row)*w*3),w*3);
                if(!out) throw std::runtime_error("Capture write failed");
                std::cout<<"Framebuffer captured: "<<capturePath<<std::endl;
                if(budCapture)capturePath.clear();
            }
            if(previewSeconds>0 && currentTime-previewStart>=previewSeconds) glfwSetWindowShouldClose(window,GLFW_TRUE);
            if(performanceEnabled && previewFrames%600==0) std::cout<<"M5 submits: trees="<<(state.forestEnabled?6:1)<<", flowers="<<RenderCounters::flowers<<", leaves="<<RenderCounters::leaves<<", draws="<<RenderCounters::draws<<", triangles="<<RenderCounters::triangles<<std::endl;
            glfwSwapBuffers(window);
            glfwPollEvents();
        }
        performance.finish();
        beforeBloom.finish();
        duringBloom.finish();
        afterBloom.finish();
        // texture / sphere / ground / shaders 在这里析构，此时 OpenGL 上下文仍有效。
    } catch (const std::exception& error) {
        std::cerr << "Scene initialization/rendering failed: " << error.what() << std::endl;
        exitCode = 1;
    }

    state.budAnimation = nullptr;
    state.flowerAnimation = nullptr;
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "Window closed. GLFW terminated." << std::endl;
    return exitCode;
}

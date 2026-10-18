cmake_minimum_required(VERSION 3.20)
project(CGHomework1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)

add_executable(CGHomework1
    src/PerformanceStats.cpp
    src/BudAnimation.cpp
    src/BudGeometry.cpp
    src/BudRenderer.cpp
    src/CandidateExport.cpp
    src/AnchorAuthoring.cpp
    src/AnchorDebugRenderer.cpp
    src/BudAnchors.cpp
    src/Mesh.cpp
    src/Model.cpp
    src/main.cpp
    src/Shader.cpp
    src/Camera.cpp
    src/Picking.cpp
    src/Ground.cpp
    src/SphereMesh.cpp
    src/Texture2D.cpp
    src/stb_image_impl.cpp
)
target_include_directories(CGHomework1 PRIVATE include)
target_include_directories(CGHomework1 SYSTEM PRIVATE third_party/stb)

# 每次构建都复制资源，不依赖可执行文件是否重新链接。
add_custom_target(copy_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:CGHomework1>/assets"
    VERBATIM
)
add_dependencies(CGHomework1 copy_assets)
target_compile_definitions(CGHomework1 PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(CGHomework1 PRIVATE glad glfw glm::glm OpenGL::GL assimp::assimp)
set_target_properties(CGHomework1 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
if(APPLE)
    target_compile_definitions(CGHomework1 PRIVATE GL_SILENCE_DEPRECATION)
endif()
if(MSVC)
    target_compile_options(CGHomework1 PRIVATE /W4)
else()
    target_compile_options(CGHomework1 PRIVATE -Wall -Wextra -Wpedantic)
endif()

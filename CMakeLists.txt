cmake_minimum_required(VERSION 3.20)
project(CGHomework2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)

# 无 OpenGL/GLFW/GLAD 依赖的 CPU 导入与权威锚点算法。
add_library(cg_geometry STATIC
    src/ExecutableDirectory.cpp
    src/ModelGeometry.cpp
    src/BudAnchors.cpp
    src/CandidateExport.cpp
)
target_include_directories(cg_geometry PUBLIC include)
target_link_libraries(cg_geometry PUBLIC glm::glm assimp::assimp)

add_executable(CGHomework1GeometryCheck src/GeometryCheck.cpp)
target_link_libraries(CGHomework1GeometryCheck PRIVATE cg_geometry)
set_target_properties(CGHomework1GeometryCheck PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

add_library(cg_terrain STATIC src/HeightField.cpp src/TerrainMesh.cpp)
target_include_directories(cg_terrain PUBLIC include)
target_link_libraries(cg_terrain PUBLIC glm::glm)
add_executable(CGHomework2TerrainCheck tests/terrain_check.cpp)
target_link_libraries(CGHomework2TerrainCheck PRIVATE cg_terrain)
set_target_properties(CGHomework2TerrainCheck PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
enable_testing()
add_test(NAME TerrainCheck COMMAND CGHomework2TerrainCheck)

add_executable(CGHomework2
    src/ForestRenderer.cpp
    src/FlowerRenderer.cpp
    src/PerformanceStats.cpp
    src/BudAnimation.cpp
    src/BudGeometry.cpp
    src/BudRenderer.cpp
    src/AnchorAuthoring.cpp
    src/AnchorDebugRenderer.cpp
    src/Mesh.cpp
    src/Model.cpp
    src/main.cpp
    src/Shader.cpp
    src/Camera.cpp
    src/Picking.cpp
    src/Terrain.cpp
    src/SphereMesh.cpp
    src/Texture2D.cpp
    src/stb_image_impl.cpp
)
target_include_directories(CGHomework2 PRIVATE include)
target_include_directories(CGHomework2 SYSTEM PRIVATE third_party/stb)

# 每次构建都复制资源，不依赖可执行文件是否重新链接。
add_custom_target(copy_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:CGHomework2>/assets"
    VERBATIM
)
add_dependencies(CGHomework2 copy_assets)
add_dependencies(CGHomework1GeometryCheck copy_assets)
target_compile_definitions(CGHomework2 PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(CGHomework2 PRIVATE glad glfw glm::glm OpenGL::GL cg_terrain cg_flowers)
set_target_properties(CGHomework2 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
if(APPLE)
    target_compile_definitions(CGHomework2 PRIVATE GL_SILENCE_DEPRECATION)
endif()
foreach(target CGHomework2 cg_geometry CGHomework1GeometryCheck cg_terrain CGHomework2TerrainCheck)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

# Compile the exact GLSL weight function as CPU GLM math for regression checks.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS assets/shaders/ground.frag)
file(READ "${CMAKE_SOURCE_DIR}/assets/shaders/ground.frag" ground_fragment)
string(REGEX MATCH "vec3 terrainWeights[^}]+}" material_weights "${ground_fragment}")
if(NOT material_weights)
    message(FATAL_ERROR "Cannot extract terrainWeights from ground.frag")
endif()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/TerrainWeights.generated.h"
    "#include <glm/glm.hpp>\nusing glm::vec3; using glm::clamp; using glm::smoothstep;\n${material_weights}\n")
add_executable(CGHomework2MaterialCheck tests/material_check.cpp)
target_include_directories(CGHomework2MaterialCheck PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(CGHomework2MaterialCheck PRIVATE cg_terrain)
set_target_properties(CGHomework2MaterialCheck PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_test(NAME MaterialCheck COMMAND CGHomework2MaterialCheck)

add_library(cg_flowers STATIC src/FlowerGeometry.cpp src/LeafGeometry.cpp src/FlowerPlacement.cpp src/FlowerAnimation.cpp src/BlossomCluster.cpp src/ForestLayout.cpp src/AmbientEffects.cpp)
target_include_directories(cg_flowers PUBLIC include)
target_link_libraries(cg_flowers PUBLIC cg_geometry cg_terrain)
add_executable(CGHomework2FlowerCheck tests/flower_check.cpp)
target_link_libraries(CGHomework2FlowerCheck PRIVATE cg_flowers)
add_test(NAME FlowerCheck COMMAND CGHomework2FlowerCheck "${CMAKE_SOURCE_DIR}/assets")
if(NOT MSVC)
    target_compile_options(cg_flowers PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(CGHomework2BloomCheck tests/bloom_check.cpp)
target_link_libraries(CGHomework2BloomCheck PRIVATE cg_flowers)
add_test(NAME BloomCheck COMMAND CGHomework2BloomCheck)
# Compile the actual deformation functions as CPU math, preventing shader/test drift.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS assets/shaders/flower.vert)
file(READ "${CMAKE_SOURCE_DIR}/assets/shaders/flower.vert" flower_vertex)
string(REGEX MATCH "vec3 bendPosition[^}]+}" bend_position "${flower_vertex}")
string(REGEX MATCH "vec3 bendNormal[^}]+}" bend_normal "${flower_vertex}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/FlowerBend.generated.h" "#include <glm/glm.hpp>\nusing glm::vec3;\n${bend_position}\n${bend_normal}\n")
target_include_directories(CGHomework2BloomCheck PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

add_executable(CGHomework2ClusterCheck tests/cluster_check.cpp)
target_link_libraries(CGHomework2ClusterCheck PRIVATE cg_flowers)
add_test(NAME ClusterCheck COMMAND CGHomework2ClusterCheck "${CMAKE_SOURCE_DIR}/assets")

add_executable(CGHomework2ForestCheck tests/forest_check.cpp)
target_link_libraries(CGHomework2ForestCheck PRIVATE cg_flowers)
add_test(NAME ForestCheck COMMAND CGHomework2ForestCheck "${CMAKE_SOURCE_DIR}/assets")

add_executable(CGHomework2AmbientCheck tests/ambient_check.cpp)
target_link_libraries(CGHomework2AmbientCheck PRIVATE cg_flowers)
add_test(NAME AmbientCheck COMMAND CGHomework2AmbientCheck)

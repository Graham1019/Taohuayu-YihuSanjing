cmake_minimum_required(VERSION 3.20)
project(CGHomework1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)

add_executable(CGHomework1 src/main.cpp)
target_compile_definitions(CGHomework1 PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(CGHomework1 PRIVATE glad glfw glm::glm OpenGL::GL)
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

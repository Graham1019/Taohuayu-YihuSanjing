#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace {
constexpr float MOVEMENT_SPEED = 4.0f;
constexpr float MOUSE_SENSITIVITY = 0.12f;
constexpr float PITCH_LIMIT = 89.0f;
constexpr float MIN_FOV = 1.0f;
constexpr float MAX_FOV = 90.0f;
}

Camera::Camera(glm::vec3 position, float yaw, float pitch)
    : Position(position), Yaw(yaw), Pitch(std::clamp(pitch, -PITCH_LIMIT, PITCH_LIMIT))
{ updateVectors(); }

glm::mat4 Camera::GetViewMatrix() const
{ return glm::lookAt(Position, Position + Front, Up); }

void Camera::ProcessKeyboard(CameraMovement direction, float deltaTime)
{
    const float distance = MOVEMENT_SPEED * deltaTime;
    if (direction == CameraMovement::Forward) Position += Front * distance;
    if (direction == CameraMovement::Backward) Position -= Front * distance;
    if (direction == CameraMovement::Left) Position -= Right * distance;
    if (direction == CameraMovement::Right) Position += Right * distance;
}

void Camera::ProcessMouseMovement(float xOffset, float yOffset)
{
    Yaw += xOffset * MOUSE_SENSITIVITY;
    Pitch = std::clamp(Pitch + yOffset * MOUSE_SENSITIVITY, -PITCH_LIMIT, PITCH_LIMIT);
    updateVectors();
}

void Camera::ProcessMouseScroll(float yOffset)
{ Zoom = std::clamp(Zoom - yOffset, MIN_FOV, MAX_FOV); }

void Camera::updateVectors()
{
    const float yaw = glm::radians(Yaw);
    const float pitch = glm::radians(Pitch);
    // yaw/pitch 转为单位前向量，再用叉乘构造正交相机坐标系。
    Front = glm::normalize(glm::vec3(std::cos(yaw) * std::cos(pitch),
                                    std::sin(pitch), std::sin(yaw) * std::cos(pitch)));
    Right = glm::normalize(glm::cross(Front, WorldUp));
    Up = glm::normalize(glm::cross(Right, Front));
}

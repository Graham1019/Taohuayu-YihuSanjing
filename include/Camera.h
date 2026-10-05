#pragma once
#include <glm/glm.hpp>

enum class CameraMovement { Forward, Backward, Left, Right };

class Camera {
public:
    explicit Camera(glm::vec3 position = {0.0f, 3.0f, 7.0f}, float yaw = -90.0f, float pitch = -25.0f);
    glm::mat4 GetViewMatrix() const;
    void ProcessKeyboard(CameraMovement direction, float deltaTime);
    void ProcessMouseMovement(float xOffset, float yOffset);
    void ProcessMouseScroll(float yOffset);
    glm::vec3 GetPosition() const { return Position; }
    float GetZoom() const { return Zoom; }
private:
    void updateVectors();
    glm::vec3 Position;
    glm::vec3 Front{0.0f, 0.0f, -1.0f};
    glm::vec3 Up{0.0f, 1.0f, 0.0f};
    glm::vec3 Right{1.0f, 0.0f, 0.0f};
    const glm::vec3 WorldUp{0.0f, 1.0f, 0.0f};
    float Yaw;
    float Pitch;
    float Zoom = 45.0f;
};

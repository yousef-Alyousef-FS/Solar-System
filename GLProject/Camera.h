#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    enum Movement { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };
    glm::vec3 Position;
    float Yaw;
    float Pitch;
    float Fov;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.5f, 2.0f), float yaw = -90.0f, float pitch = 0.0f, float fov = 45.0f);
    glm::mat4 GetViewMatrix() const;
    void ProcessKeyboard(Movement dir, float deltaTime);
    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);
    void ProcessMouseScroll(float yoffset);
};
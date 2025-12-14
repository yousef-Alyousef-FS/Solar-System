#include "Camera.h"

Camera::Camera(glm::vec3 position, float yaw, float pitch, float fov)
    : Position(position), Yaw(yaw), Pitch(pitch), Fov(fov) {}

glm::mat4 Camera::GetViewMatrix() const {
    glm::vec3 front;
    front.x = cosf(glm::radians(Yaw)) * cosf(glm::radians(Pitch));
    front.y = sinf(glm::radians(Pitch));
    front.z = sinf(glm::radians(Yaw)) * cosf(glm::radians(Pitch));
    front = glm::normalize(front);
    return glm::lookAt(Position, Position + front, glm::vec3(0.0f, 1.0f, 0.0f));
}

void Camera::ProcessKeyboard(Movement dir, float deltaTime) {
    float velocity = 2.5f * deltaTime;
    glm::vec3 front;
    front.x = cosf(glm::radians(Yaw)) * cosf(glm::radians(Pitch));
    front.y = sinf(glm::radians(Pitch));
    front.z = sinf(glm::radians(Yaw)) * cosf(glm::radians(Pitch));
    front = glm::normalize(front);
    glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
    if (dir == FORWARD) Position += front * velocity;
    if (dir == BACKWARD) Position -= front * velocity;
    if (dir == LEFT) Position -= right * velocity;
    if (dir == RIGHT) Position += right * velocity;
    if (dir == UP) Position.y += velocity;
    if (dir == DOWN) Position.y -= velocity;
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;
    Yaw += xoffset;
    Pitch += yoffset;
    if (constrainPitch) {
        if (Pitch > 89.0f) Pitch = 89.0f;
        if (Pitch < -89.0f) Pitch = -89.0f;
    }
}

void Camera::ProcessMouseScroll(float yoffset) {
    Fov -= yoffset;
    if (Fov < 10.0f) Fov = 10.0f;
    if (Fov > 90.0f) Fov = 90.0f;
}

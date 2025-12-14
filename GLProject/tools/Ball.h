#pragma once
#ifndef BALL_H
#define BALL_H

#include <vector>
#include <glm/glm.hpp>
#include <learnopengl/shader_m.h>
#include <glad/glad.h>

class Ball {
public:
    Ball(float radius, int sectorCount = 48, int stackCount = 48);
    ~Ball();

    void setColor(const glm::vec3& c) { color = c; }
    void setModel(const glm::mat4& m) { model = m; }

    // draw with shader that expects uMVP, uModel, uNormalMat, uColor, uEmission, uLightPos, uViewPos, uLightOn
    void draw(Shader& shader, const glm::mat4& view, const glm::mat4& proj, const glm::vec3& lightPos, const glm::vec3& viewPos, float emission, bool lightOn);

private:
    void createSphere(int sectorCount, int stackCount);

    GLuint VAO, VBO, EBO;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    glm::vec3 color;
    glm::mat4 model;
    float radius;
};

#endif // BALL_H

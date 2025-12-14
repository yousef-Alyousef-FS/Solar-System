#include "Ball.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

Ball::Ball(float radius_, int sectorCount, int stackCount) : VAO(0), VBO(0), EBO(0), color(1.0f), model(1.0f), radius(radius_) {
    createSphere(sectorCount, stackCount);

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // pos (3) + normal (3) + uv (2) => stride = 8 floats
    constexpr GLsizei STRIDE = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, STRIDE, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

Ball::~Ball() {
    if (EBO) glDeleteBuffers(1, &EBO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (VAO) glDeleteVertexArrays(1, &VAO);
}

void Ball::createSphere(int sectorCount, int stackCount) {
    vertices.clear();
    indices.clear();
    const float PI_LOC = glm::pi<float>();
    for (int i = 0; i <= stackCount; ++i) {
        float stackAngle = PI_LOC / 2 - i * PI_LOC / stackCount;
        float xy = cosf(stackAngle);
        float z = sinf(stackAngle);
        for (int j = 0; j <= sectorCount; ++j) {
            float sectorAngle = j * 2.0f * PI_LOC / sectorCount;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            // position
            float px = x * radius;
            float py = z * radius;
            float pz = y * radius;
            vertices.push_back(px);
            vertices.push_back(py);
            vertices.push_back(pz);
            // normal (same as position normalized for unit sphere)
            glm::vec3 n = glm::normalize(glm::vec3(x, z, y));
            vertices.push_back(n.x);
            vertices.push_back(n.y);
            vertices.push_back(n.z);
            // uv coordinates (equirectangular mapping)
            float u = (float)j / (float)sectorCount;
            float v = 1.0f - (float)i / (float)stackCount; // flip V so texture appears upright
            vertices.push_back(u);
            vertices.push_back(v);
        }
    }
    for (int i = 0; i < stackCount; ++i) {
        int k1 = i * (sectorCount + 1);
        int k2 = k1 + sectorCount + 1;
        for (int j = 0; j < sectorCount; ++j) {
            if (i != 0) { indices.push_back(k1 + j); indices.push_back(k2 + j); indices.push_back(k1 + j + 1); }
            if (i != (stackCount - 1)) { indices.push_back(k1 + j + 1); indices.push_back(k2 + j); indices.push_back(k2 + j + 1); }
        }
    }
}

void Ball::draw(Shader& shader, const glm::mat4& view, const glm::mat4& proj, const glm::vec3& lightPos, const glm::vec3& viewPos, float emission, bool lightOn) {
    shader.use();
    glm::mat4 mvp = proj * view * model;
    glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));
    shader.setMat4("uMVP", mvp);
    shader.setMat4("uModel", model);
    shader.setMat3("uNormalMat", normalMat);
    shader.setVec3("uColor", color);
    shader.setVec3("uLightPos", lightPos);
    shader.setVec3("uViewPos", viewPos);
    shader.setFloat("uEmission", emission);
    shader.setBool("uLightOn", lightOn);

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

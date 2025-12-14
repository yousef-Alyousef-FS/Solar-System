// Solar System Simulation - organized for readability
// Purpose: 3D simplified Sun/Earth/Moon with eclipse events and interactive camera

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include "tools/Ball.h"
#include <learnopengl/shader_m.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// ------------------------- Constants ---------------------------------
static const float PI_F = glm::pi<float>();

// Controls summary (for instructor):
//  - Right mouse + move: look around
//  - WASD: move camera
//  - Q/E: move camera up/down
//  - Scroll: zoom
//  - G: accelerate to next solar eclipse then pause
//  - H: accelerate to next lunar eclipse then pause
//  - J: reset simulation
//  - SPACE: toggle sun

// ------------------------- Shader files ----------------------------
// Shaders are stored in project 'shaders/generated' and are loaded at runtime.
// Sphere shader: shaders/generated/sphere.vs  & shaders/generated/sphere.fs
// Line shader:   shaders/generated/line.vs    & shaders/generated/line.fs

// ------------------------- Camera & input ----------------------------
static float lastX = 400.0f, lastY = 300.0f;
static float yaw = -90.0f, pitch = 0.0f;
static bool firstMouse = true;
static bool rightMouseDown = false;
static float fov = 45.0f;
static glm::vec3 cameraPos(0.0f, 0.5f, 2.0f);

void framebuffer_size_cb(GLFWwindow* w, int width, int height){ glViewport(0,0,width,height); }
void scroll_cb(GLFWwindow* w, double x, double y){ fov -= (float)y; if(fov<10) fov=10; if(fov>90) fov=90; }
void mouse_button_cb(GLFWwindow* w, int button, int action, int mods){
    if(button==GLFW_MOUSE_BUTTON_RIGHT){
        if(action==GLFW_PRESS) { rightMouseDown = true; glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED); firstMouse=true; }
        else { rightMouseDown = false; glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_NORMAL); }
    }
}
void cursor_pos_cb(GLFWwindow* w, double xpos, double ypos){
    if(!rightMouseDown) return;
    if(firstMouse){ lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos; lastY = (float)ypos;
    float sensitivity = 0.1f;
    xoffset *= sensitivity; yoffset *= sensitivity;
    yaw += xoffset; pitch += yoffset;
    if(pitch > 89.0f) pitch = 89.0f;
    if(pitch < -89.0f) pitch = -89.0f;
}

// ------------------------- Helpers: shaders/sphere -------------------
static unsigned int compileShader(const char* src, GLenum type){
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    int ok; char buf[512];
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){ glGetShaderInfoLog(s,512,NULL,buf); std::cerr<<"Shader compile error: "<<buf<<"\n"; }
    return s;
}

static unsigned int linkProgram(unsigned int vs, unsigned int fs){
    unsigned int p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    int ok; char buf[512];
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if(!ok){ glGetProgramInfoLog(p,512,NULL,buf); std::cerr<<"Program link error: "<<buf<<"\n"; }
    return p;
}

static void createSphereMesh(int sectorCount, int stackCount, std::vector<float>& vertices, std::vector<unsigned int>& indices){
    vertices.clear(); indices.clear();
    for(int i=0;i<=stackCount;++i){
        float stackAngle = PI_F/2 - i * PI_F / stackCount;
        float xy = cosf(stackAngle);
        float z = sinf(stackAngle);
        for(int j=0;j<=sectorCount;++j){
            float sectorAngle = j * 2.0f * PI_F / sectorCount;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            vertices.push_back(x); vertices.push_back(z); vertices.push_back(y);
            vertices.push_back(x); vertices.push_back(z); vertices.push_back(y);
        }
    }
    for(int i=0;i<stackCount;++i){
        int k1 = i * (sectorCount + 1);
        int k2 = k1 + sectorCount + 1;
        for(int j=0;j<sectorCount;++j){
            if(i!=0){ indices.push_back(k1 + j); indices.push_back(k2 + j); indices.push_back(k1 + j +1); }
            if(i != (stackCount-1)){ indices.push_back(k1 + j +1); indices.push_back(k2 + j); indices.push_back(k2 + j +1); }
        }
    }
}

// ------------------------- Eclipse detection ------------------------
static bool isSolarEclipse(const glm::vec3& sunPos, float sunR, const glm::vec3& earthPos, float earthR, const glm::vec3& moonPos, float moonR){
    glm::vec3 ES = sunPos - earthPos;
    glm::vec3 EM = moonPos - earthPos;
    float cosang = glm::dot(glm::normalize(ES), glm::normalize(EM));
    float ang = acosf(glm::clamp(cosang, -1.0f, 1.0f));
    float threshold = glm::radians(1.0f);
    if(ang > threshold) return false;
    float dSun = glm::length(sunPos - earthPos);
    float dMoon = glm::length(moonPos - earthPos);
    float angSun = asinf(glm::clamp(sunR / dSun, -1.0f, 1.0f));
    float angMoon = asinf(glm::clamp(moonR / dMoon, -1.0f, 1.0f));
    const float EPS = 0.02f;
    return angMoon >= angSun * (1.0f - EPS);
}
static bool isLunarEclipse(const glm::vec3& sunPos, float sunR, const glm::vec3& earthPos, float earthR, const glm::vec3& moonPos, float moonR){
    glm::vec3 MS = sunPos - moonPos;
    glm::vec3 ME = earthPos - moonPos;
    float cosang = glm::dot(glm::normalize(MS), glm::normalize(ME));
    float ang = acosf(glm::clamp(cosang, -1.0f, 1.0f));
    float threshold = glm::radians(1.0f);
    if(ang > threshold) return false;
    float dSun = glm::length(sunPos - moonPos);
    float dEarth = glm::length(earthPos - moonPos);
    float angSun = asinf(glm::clamp(sunR / dSun, -1.0f, 1.0f));
    float angEarth = asinf(glm::clamp(earthR / dEarth, -1.0f, 1.0f));
    const float EPS = 0.02f;
    return angEarth >= angSun * (1.0f - EPS);
}

// ------------------------- Main -------------------------------------
int main() {
    // initialize GLFW/GLAD
    if (!glfwInit()) { std::cerr << "Failed to init GLFW\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1200, 800, "Solar System 3D", NULL, NULL);
    if (!window) { std::cerr << "Failed to create window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_cb);
    glfwSetScrollCallback(window, scroll_cb);
    glfwSetMouseButtonCallback(window, mouse_button_cb);
    glfwSetCursorPosCallback(window, cursor_pos_cb);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cerr << "Failed to init GLAD\n"; return -1; }

    // Load shaders from files
    Shader sphereShader("shaders/generated/sphere.vs", "shaders/generated/sphere.fs");
    Shader lineShader("shaders/generated/line.vs", "shaders/generated/line.fs");
    unsigned int lineProg = lineShader.ID;

    // Load Earth texture (expects file at provided absolute path)
    unsigned int earthTex = 0;
    {
        int tw, th, tn;
        stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(R"(D:\Downloads\Telegram Desktop\Lecture5\Lecture5\GLProject\textures\earth.jpg)", &tw, &th, &tn, 0);
        if (data) {
            glGenTextures(1, &earthTex);
            glBindTexture(GL_TEXTURE_2D, earthTex);
            GLenum fmt = (tn == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, fmt, tw, th, 0, fmt, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            stbi_image_free(data);
            std::cout << "Loaded earth texture ("<<tw<<"x"<<th<<")\n";
        } else {
            std::cerr << "Failed to load earth texture: D:\\Downloads\\Telegram Desktop\\Lecture5\\Lecture5\\GLProject\\textures\\earth.jpg\n";
        }
    }

    // world parameters (adjusted ratios to allow eclipses reliably)
    glm::vec3 sunPos(0.0f, 0.0f, 0.0f);
    // adjusted sizes/distances for clearer visualization (not to scale)
    float sunR = 0.15f;
    float earthR = 0.12f;
    float moonR = 0.08f;
    float a = 0.6f; // semi-major (closer)
    float b = 0.45f; // semi-minor (closer)
    float earthOrbitAng = 0.0f;
    float moonOrbitAng = 0.0f;
    float earthOrbitSpeed = 0.4f;
    float moonOrbitSpeed = 1.6f;
    float timeSpeed = 1.0f;
    bool sunOn = true;

    // Earth's self-rotation parameters
    float earthSelfAng = 0.0f;            // current self-rotation angle (radians)
    const float earthSelfSpeed = 3.0f;    // rotation speed (radians per second)

    // Create VAO/VBO for earth orbit (ellipse) and moon orbit (unit circle)
    const int ORBIT_SEG = 128;
    std::vector<float> earthOrbitVerts; earthOrbitVerts.reserve(ORBIT_SEG * 3);
    for (int i = 0; i < ORBIT_SEG; ++i) { float t = (float)i / (float)ORBIT_SEG * 2.0f * PI_F; float ex = cosf(t); float ez = sinf(t); earthOrbitVerts.push_back(ex); earthOrbitVerts.push_back(0.0f); earthOrbitVerts.push_back(ez); }
    unsigned int VAO_earthOrbit, VBO_earthOrbit;
    glGenVertexArrays(1, &VAO_earthOrbit);
    glGenBuffers(1, &VBO_earthOrbit);
    glBindVertexArray(VAO_earthOrbit);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_earthOrbit);
    glBufferData(GL_ARRAY_BUFFER, earthOrbitVerts.size() * sizeof(float), earthOrbitVerts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    std::vector<float> moonCircleVerts; moonCircleVerts.reserve(ORBIT_SEG * 3);
    for (int i = 0; i < ORBIT_SEG; ++i) { float t = (float)i / (float)ORBIT_SEG * 2.0f * PI_F; moonCircleVerts.push_back(cosf(t)); moonCircleVerts.push_back(0.0f); moonCircleVerts.push_back(sinf(t)); }
    unsigned int VAO_moonOrbit, VBO_moonOrbit;
    glGenVertexArrays(1, &VAO_moonOrbit);
    glGenBuffers(1, &VBO_moonOrbit);
    glBindVertexArray(VAO_moonOrbit);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_moonOrbit);
    glBufferData(GL_ARRAY_BUFFER, moonCircleVerts.size() * sizeof(float), moonCircleVerts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // create  Ball objects 
    Ball sunBall(sunR, 48, 48);
    Ball earthBall(earthR, 48, 48);
    Ball moonBall(moonR, 48, 48);
    sunBall.setColor(glm::vec3(1.0f, 0.95f, 0.6f));
    earthBall.setColor(glm::vec3(0.18f, 0.6f, 0.9f));
    moonBall.setColor(glm::vec3(0.8f, 0.8f, 0.82f));

    glEnable(GL_DEPTH_TEST);

    // acceleration-to-event flags
    bool accelToSolar = false;
    bool accelToLunar = false;
    const float accelRate = 3.5f; // multiplier growth per second-ish

    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - lastTime);
        lastTime = now;

        // input: WASD QE
        const float camSpeed = 2.5f * dt;
        glm::vec3 front;
        front.x = cosf(glm::radians(yaw)) * cosf(glm::radians(pitch));
        front.y = sinf(glm::radians(pitch));
        front.z = sinf(glm::radians(yaw)) * cosf(glm::radians(pitch));
        front = glm::normalize(front);
        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += front * camSpeed;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= front * camSpeed;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPos -= right * camSpeed;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPos += right * camSpeed;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) cameraPos.y += camSpeed;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) cameraPos.y -= camSpeed;

        // special controls G/H/J/SPACE
        static bool gLast = false, hLast = false, jLast = false, spaceLast = false;
        bool gNow = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
        bool hNow = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
        bool jNow = glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS;
        bool spaceNow = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (gNow && !gLast) { accelToSolar = true; accelToLunar = false; std::cout << "Accelerating to next solar eclipse...\n"; }
        if (hNow && !hLast) { accelToLunar = true; accelToSolar = false; std::cout << "Accelerating to next lunar eclipse...\n"; }
        if (jNow && !jLast) { timeSpeed = 1.0f; earthOrbitAng = 0.0f; moonOrbitAng = 0.0f; accelToSolar = accelToLunar = false; std::cout << "Simulation reset\n"; }
        if (spaceNow && !spaceLast) { sunOn = !sunOn; std::cout << "Sun toggled " << (sunOn ? "ON" : "OFF") << "\n"; }
        gLast = gNow; hLast = hNow; jLast = jNow; spaceLast = spaceNow;

        // accelerate toward events if flags set
        if(accelToSolar){ // speed up gradually until solar eclipse
            timeSpeed *= 1.0f + accelRate * dt;
        }
        if(accelToLunar){
            timeSpeed *= 1.0f + accelRate * dt;
        }

        // cap timeSpeed to avoid overflow
        if(timeSpeed > 1e6f) timeSpeed = 1e6f;

        // advance simulation
        earthOrbitAng += earthOrbitSpeed * timeSpeed * dt;
        moonOrbitAng += moonOrbitSpeed * timeSpeed * dt;

        //  advance Earth's self-rotation (uses same timeSpeed scaling so it slows/pauses with the sim)
        earthSelfAng += earthSelfSpeed * timeSpeed * dt;
        if(earthSelfAng > 2.0f*PI_F) earthSelfAng -= 2.0f*PI_F;

        // Earth position (ellipse in XZ plane)
        glm::vec3 earthPos;
        earthPos.x = a * cosf(earthOrbitAng);
        earthPos.y = 0.0f;
        earthPos.z = b * sinf(earthOrbitAng);

        // Moon position around Earth (circle in plane of earth orbit)
        float moonRadius = 0.22f; // closer moon
        glm::vec3 moonPos;
        moonPos.x = earthPos.x + moonRadius * cosf(moonOrbitAng);
        moonPos.y = 0.0f;
        moonPos.z = earthPos.z + moonRadius * sinf(moonOrbitAng);

        // eclipse detection
        bool solar = isSolarEclipse(sunPos, sunR, earthPos, earthR, moonPos, moonR);
        bool lunar = isLunarEclipse(sunPos, sunR, earthPos, earthR, moonPos, moonR);

        // handle event arrival
        if(accelToSolar && solar){
            accelToSolar = false;
            timeSpeed = 0.0f; // stop
            // position camera at Earth's surface facing sun (slightly above surface)
            glm::vec3 viewDir = glm::normalize(sunPos - earthPos);
            cameraPos = earthPos + viewDir * (earthR + 0.0015f);
            yaw = glm::degrees(atan2(viewDir.z, viewDir.x)) - 90.0f;
            pitch = glm::degrees(asin(viewDir.y));
            std::cout << "Solar eclipse occurred. Simulation paused.\n";
        }
        if(accelToLunar && lunar){
            accelToLunar = false;
            timeSpeed = 0.0f;
            glm::vec3 viewDir = glm::normalize(moonPos - earthPos);
            cameraPos = earthPos + viewDir * (earthR + 0.0015f);
            yaw = glm::degrees(atan2(viewDir.z, viewDir.x)) - 90.0f;
            pitch = glm::degrees(asin(viewDir.y));
            std::cout << "Lunar eclipse occurred. Simulation paused.\n";
        }

        // render
        int width, height; glfwGetFramebufferSize(window,&width,&height);
        glViewport(0,0,width,height);
        glClearColor(0.02f,0.02f,0.04f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // camera matrices
        glm::vec3 camFront;
        camFront.x = cosf(glm::radians(yaw)) * cosf(glm::radians(pitch));
        camFront.y = sinf(glm::radians(pitch));
        camFront.z = sinf(glm::radians(yaw)) * cosf(glm::radians(pitch));
        camFront = glm::normalize(camFront);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + camFront, glm::vec3(0.0f,1.0f,0.0f));
        glm::mat4 proj = glm::perspective(glm::radians(fov), (float)width/(float)height, 0.01f, 100.0f);

        // use sphere shader for bodies
        // note: line shader will be used for orbits
        // draw sun
        sphereShader.use();
        // set sun model and draw via Ball API
        sunBall.setModel(glm::translate(glm::mat4(1.0f), sunPos) * glm::scale(glm::mat4(1.0f), glm::vec3(sunR)));
        // ensure texture disabled for sun
        sphereShader.setBool("uUseTexture", false);
        sunBall.draw(sphereShader, view, proj, sunPos, cameraPos, sunOn?1.0f:0.05f, sunOn);

        //  draw earth orbit (ellipse) using line shader for clarity
        lineShader.use();
        int locMVP_line = glGetUniformLocation(lineShader.ID, "uMVP");
        int locColor_line = glGetUniformLocation(lineShader.ID, "uColor");
        // model for earth orbit: scale unit circle to (a,b) ellipse
        glm::mat4 modelOrbitEarth = glm::scale(glm::mat4(1.0f), glm::vec3(a, 1.0f, b));
        glm::mat4 mvpOrbitEarth = proj * view * modelOrbitEarth;
        glUniformMatrix4fv(locMVP_line, 1, GL_FALSE, glm::value_ptr(mvpOrbitEarth));
        glUniform3f(locColor_line, 0.6f, 0.6f, 0.6f);
        glBindVertexArray(VAO_earthOrbit);
        glDrawArrays(GL_LINE_LOOP, 0, ORBIT_SEG);
        glBindVertexArray(0);

        //  draw moon orbit around Earth (translated & scaled unit circle)
        glm::mat4 modelOrbitMoon = glm::translate(glm::mat4(1.0f), earthPos);
        modelOrbitMoon = glm::scale(modelOrbitMoon, glm::vec3(moonRadius, 1.0f, moonRadius));
        glm::mat4 mvpOrbitMoon = proj * view * modelOrbitMoon;
        glUniformMatrix4fv(locMVP_line, 1, GL_FALSE, glm::value_ptr(mvpOrbitMoon));
        glUniform3f(locColor_line, 0.45f, 0.45f, 0.45f);
        glBindVertexArray(VAO_moonOrbit);
        glDrawArrays(GL_LINE_LOOP, 0, ORBIT_SEG);
        glBindVertexArray(0);

        // draw earth and moon via Ball API
        // enable texture for earth if loaded
        sphereShader.use();
        if (earthTex) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, earthTex);
            sphereShader.setInt("uTexture", 0);
            sphereShader.setBool("uUseTexture", true);
        } else {
            sphereShader.setBool("uUseTexture", false);
        }
        earthBall.setModel(glm::translate(glm::mat4(1.0f), earthPos) * glm::rotate(glm::mat4(1.0f), earthSelfAng, glm::vec3(0.0f,1.0f,0.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(earthR)));
        float earthEmission = solar ? 0.0f : 0.0f;
        // if texture used, shader will ignore uColor; set fallback color anyway
        earthBall.setColor( glm::vec3(0.18f,0.6f,0.9f) * (solar ? 0.18f : 1.0f) );
        earthBall.draw(sphereShader, view, proj, sunPos, cameraPos, earthEmission, sunOn);
        // disable texture afterwards
        sphereShader.setBool("uUseTexture", false);

        // draw moon
        moonBall.setModel(glm::translate(glm::mat4(1.0f), moonPos) * glm::scale(glm::mat4(1.0f), glm::vec3(moonR)));
        moonBall.setColor( glm::vec3(0.8f,0.8f,0.82f) * (lunar ? 0.25f : 1.0f) );
        moonBall.draw(sphereShader, view, proj, sunPos, cameraPos, sunOn?0.0f:0.3f, sunOn);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // cleanup
    // Ball destructors will delete their buffers automatically
    // delete orbit VAOs/VBOs and line program
     unsigned int tmpVAO = 0; // placeholders to avoid unused warnings when removing
     glDeleteVertexArrays(1, &VAO_earthOrbit);
     glDeleteBuffers(1, &VBO_earthOrbit);
     glDeleteVertexArrays(1, &VAO_moonOrbit);
     glDeleteBuffers(1, &VBO_moonOrbit);

    // sphere shader program is managed by Shader class; delete program explicitly
    glDeleteProgram(sphereShader.ID);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}


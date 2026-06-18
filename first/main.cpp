#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "shader.h"
#include "camera.h"

#include <iostream>
#include <vector>
#include <cmath>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// camera
Camera camera(glm::vec3(0.0f, 3.0f, 7.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// 機器人控制與動畫變數
glm::vec3 robotGlobalPos = glm::vec3(0.0f, 0.0f, 0.0f);
float robotYaw = 0.0f;
float robotMoveSpeed = 3.0f;
float robotTurnSpeed = 2.0f;
bool isMoving = false;

int main()
{
    // glfw initialize
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Robot with Awesome Face", NULL, NULL);
    if (window == NULL) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback); // 已修正引數問題
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);

    Shader ourShader("shader.vs", "shader.fs");

    // ==========================================================================
    // 重新定義頂點：包含 3D 位置 (X,Y,Z) 與 紋理座標 (U,V)
    // ==========================================================================
    float x = 0.5f; float y = 0.5f; float z = 0.5f;
    float vertices[] = {
        // 位置              // 紋理座標
        -x, -y, -z,  0.0f, 0.0f,
         x, -y, -z,  1.0f, 0.0f,
         x,  y, -z,  1.0f, 1.0f,
         x,  y, -z,  1.0f, 1.0f,
        -x,  y, -z,  0.0f, 1.0f,
        -x, -y, -z,  0.0f, 0.0f,

        -x, -y,  z,  0.0f, 0.0f,
         x, -y,  z,  1.0f, 0.0f,
         x,  y,  z,  1.0f, 1.0f,
         x,  y,  z,  1.0f, 1.0f,
        -x,  y,  z,  0.0f, 1.0f,
        -x, -y,  z,  0.0f, 0.0f,

        -x,  y,  z,  1.0f, 0.0f,
        -x,  y, -z,  1.0f, 1.0f,
        -x, -y, -z,  0.0f, 1.0f,
        -x, -y, -z,  0.0f, 1.0f,
        -x, -y,  z,  0.0f, 0.0f,
        -x,  y,  z,  1.0f, 0.0f,

         x,  y,  z,  1.0f, 0.0f,
         x,  y, -z,  1.0f, 1.0f,
         x, -y, -z,  0.0f, 1.0f,
         x, -y, -z,  0.0f, 1.0f,
         x, -y,  z,  0.0f, 0.0f,
         x,  y,  z,  1.0f, 0.0f,

        -x, -y, -z,  0.0f, 1.0f,
         x, -y, -z,  1.0f, 1.0f,
         x, -y,  z,  1.0f, 0.0f,
         x, -y,  z,  1.0f, 0.0f,
        -x, -y,  z,  0.0f, 0.0f,
        -x, -y, -z,  0.0f, 1.0f,

        -x,  y, -z,  0.0f, 1.0f,
         x,  y, -z,  1.0f, 1.0f,
         x,  y,  z,  1.0f, 0.0f,
         x,  y,  z,  1.0f, 0.0f,
        -x,  y,  z,  0.0f, 0.0f,
        -x,  y, -z,  0.0f, 1.0f
    };

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // 位置屬性 (Location = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // 紋理座標屬性 (Location = 1)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // ==========================================================================
    // 載入 awesome.png 紋理
    // ==========================================================================
    unsigned int textureFace;
    glGenTextures(1, &textureFace);
    glBindTexture(GL_TEXTURE_2D, textureFace);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true); // 翻轉 Y 軸避免貼圖上下顛倒
    unsigned char* data = stbi_load("awesomeface.png", &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrChannels == 4) format = GL_RGBA; // 自動支援帶有透明度的 png

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture: awesome.png" << std::endl;
    }
    stbi_image_free(data);

    ourShader.use();
    ourShader.setInt("texture1", 0);

    // 各部件顏色
    glm::vec3 cTorso(0.6f, 0.6f, 0.6f);
    glm::vec3 cHead(0.7f, 0.7f, 0.7f);
    glm::vec3 cLimbs(0.4f, 0.5f, 0.6f);
    glm::vec3 cLowerLimbs(0.3f, 0.3f, 0.3f);
    glm::vec3 cHand(0.8f, 0.6f, 0.2f);

    float walkIntensity = 0.0f;
    float walkTimer = 0.0f;

    // Render loop
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        ourShader.setMat4("projection", projection);
        glm::mat4 view = camera.GetViewMatrix();
        ourShader.setMat4("view", view);

        glBindVertexArray(VAO);

        // 動畫增量計算
        walkTimer += deltaTime * 8.0f;
        if (isMoving) walkIntensity = glm::mix(walkIntensity, 1.0f, deltaTime * 6.0f);
        else          walkIntensity = glm::mix(walkIntensity, 0.0f, deltaTime * 6.0f);

        float wave = sin(walkTimer) * walkIntensity;
        float waveCos = cos(walkTimer) * walkIntensity;

        float armSwing = wave * glm::radians(35.0f);
        float legSwing = wave * glm::radians(25.0f);
        float kneeSwing = (waveCos + walkIntensity) * 0.5f * glm::radians(20.0f);
        float bodyBob = abs(wave) * 0.05f;

        // 1. 基底根節點
        glm::mat4 rootM = glm::translate(glm::mat4(1.0f), robotGlobalPos + glm::vec3(0.0f, bodyBob, 0.0f));
        rootM = glm::rotate(rootM, robotYaw, glm::vec3(0.0f, 1.0f, 0.0f));

        // 預設關閉紋理貼圖，使用純色
        ourShader.setBool("useTexture", false);

        // 2. 軀幹 (Torso)
        glm::mat4 torsoM = glm::scale(rootM, glm::vec3(1.0f, 1.4f, 0.6f));
        ourShader.setMat4("model", torsoM);
        ourShader.setVec3("objectColor", cTorso);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // 3. 頭部 (Head)
        glm::mat4 headLocal = glm::translate(rootM, glm::vec3(0.0f, 1.05f, 0.0f));
        headLocal = glm::rotate(headLocal, wave * 0.03f, glm::vec3(0.0f, 1.0f, 0.0f));

        glm::mat4 headM = glm::scale(headLocal, glm::vec3(0.5f, 0.5f, 0.5f));
        ourShader.setMat4("model", headM);
        ourShader.setVec3("objectColor", cHead);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // ==========================================================================
        // 【核心變更】移除舊的五官立方體，改在頭的前方畫一面 awesome 貼圖
        // ==========================================================================
        ourShader.setBool("useTexture", true);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureFace);

        // 把一張非常薄的立方體（或平面）貼在頭部正前方 (Z 軸外露一點點 0.251f 避免 z-fighting)
        glm::mat4 faceM = glm::translate(headLocal, glm::vec3(0.0f, 0.0f, 0.251f));
        faceM = glm::scale(faceM, glm::vec3(0.45f, 0.45f, 0.01f)); // 稍微縮小符合臉部比例
        ourShader.setMat4("model", faceM);
        glDrawArrays(GL_TRIANGLES, 6, 6); // 只畫面向 +Z 的那面（第 6 到第 12 個頂點）

        // 畫完臉部貼圖後，關閉貼圖模式，好讓手腳繼續畫單色
        ourShader.setBool("useTexture", false);

        // 畫左右耳朵 (依附於 headLocal)
        ourShader.setMat4("model", glm::scale(glm::translate(headLocal, glm::vec3(-0.27f, 0.0f, 0.0f)), glm::vec3(0.06f, 0.18f, 0.1f)));
        ourShader.setVec3("objectColor", cHead); glDrawArrays(GL_TRIANGLES, 0, 36);
        ourShader.setMat4("model", glm::scale(glm::translate(headLocal, glm::vec3(0.27f, 0.0f, 0.0f)), glm::vec3(0.06f, 0.18f, 0.1f)));
        ourShader.setVec3("objectColor", cHead); glDrawArrays(GL_TRIANGLES, 0, 36);

        // 4. 左手臂系統
        glm::mat4 leftUpperArmM = glm::translate(rootM, glm::vec3(-0.75f, 0.4f, 0.0f));
        leftUpperArmM = glm::rotate(leftUpperArmM, armSwing, glm::vec3(1.0f, 0.0f, 0.0f));
        leftUpperArmM = glm::translate(leftUpperArmM, glm::vec3(0.0f, -0.2f, 0.0f));
        ourShader.setMat4("model", glm::scale(leftUpperArmM, glm::vec3(0.3f, 0.6f, 0.3f)));
        ourShader.setVec3("objectColor", cLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 leftLowerArmM = glm::translate(leftUpperArmM, glm::vec3(0.0f, -0.3f, 0.0f));
        leftLowerArmM = glm::rotate(leftLowerArmM, glm::radians(-15.0f) * (walkIntensity > 0.1f ? 1.0f : walkIntensity), glm::vec3(1.0f, 0.0f, 0.0f));
        leftLowerArmM = glm::translate(leftLowerArmM, glm::vec3(0.0f, -0.25f, 0.0f));
        ourShader.setMat4("model", glm::scale(leftLowerArmM, glm::vec3(0.25f, 0.5f, 0.25f)));
        ourShader.setVec3("objectColor", cLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 leftHandM = glm::translate(leftLowerArmM, glm::vec3(0.0f, -0.325f, 0.0f));
        ourShader.setMat4("model", glm::scale(leftHandM, glm::vec3(0.2f, 0.15f, 0.2f)));
        ourShader.setVec3("objectColor", cHand); glDrawArrays(GL_TRIANGLES, 0, 36);

        // 5. 右手臂系統
        glm::mat4 rightUpperArmM = glm::translate(rootM, glm::vec3(0.75f, 0.4f, 0.0f));
        rightUpperArmM = glm::rotate(rightUpperArmM, -armSwing, glm::vec3(1.0f, 0.0f, 0.0f));
        rightUpperArmM = glm::translate(rightUpperArmM, glm::vec3(0.0f, -0.2f, 0.0f));
        ourShader.setMat4("model", glm::scale(rightUpperArmM, glm::vec3(0.3f, 0.6f, 0.3f)));
        ourShader.setVec3("objectColor", cLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 rightLowerArmM = glm::translate(rightUpperArmM, glm::vec3(0.0f, -0.3f, 0.0f));
        rightLowerArmM = glm::rotate(rightLowerArmM, glm::radians(-15.0f) * (walkIntensity > 0.1f ? 1.0f : walkIntensity), glm::vec3(1.0f, 0.0f, 0.0f));
        rightLowerArmM = glm::translate(rightLowerArmM, glm::vec3(0.0f, -0.25f, 0.0f));
        ourShader.setMat4("model", glm::scale(rightLowerArmM, glm::vec3(0.25f, 0.5f, 0.25f)));
        ourShader.setVec3("objectColor", cLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 rightHandM = glm::translate(rightLowerArmM, glm::vec3(0.0f, -0.325f, 0.0f));
        ourShader.setMat4("model", glm::scale(rightHandM, glm::vec3(0.2f, 0.15f, 0.2f)));
        ourShader.setVec3("objectColor", cHand); glDrawArrays(GL_TRIANGLES, 0, 36);

        // 6. 左腿系統
        glm::mat4 leftThighM = glm::translate(rootM, glm::vec3(-0.25f, -0.7f, 0.0f));
        leftThighM = glm::rotate(leftThighM, -legSwing, glm::vec3(1.0f, 0.0f, 0.0f));
        leftThighM = glm::translate(leftThighM, glm::vec3(0.0f, -0.3f, 0.0f));
        ourShader.setMat4("model", glm::scale(leftThighM, glm::vec3(0.35f, 0.6f, 0.35f)));
        ourShader.setVec3("objectColor", cLowerLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 leftCalfM = glm::translate(leftThighM, glm::vec3(0.0f, -0.3f, 0.0f));
        leftCalfM = glm::rotate(leftCalfM, kneeSwing, glm::vec3(1.0f, 0.0f, 0.0f));
        leftCalfM = glm::translate(leftCalfM, glm::vec3(0.0f, -0.35f, 0.0f));
        ourShader.setMat4("model", glm::scale(leftCalfM, glm::vec3(0.3f, 0.7f, 0.3f)));
        ourShader.setVec3("objectColor", cLowerLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 leftFootM = glm::translate(leftCalfM, glm::vec3(0.0f, -0.425f, 0.1f));
        ourShader.setMat4("model", glm::scale(leftFootM, glm::vec3(0.32f, 0.15f, 0.5f)));
        ourShader.setVec3("objectColor", cLowerLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        // 7. 右腿系統
        glm::mat4 rightThighM = glm::translate(rootM, glm::vec3(0.25f, -0.7f, 0.0f));
        rightThighM = glm::rotate(rightThighM, legSwing, glm::vec3(1.0f, 0.0f, 0.0f));
        rightThighM = glm::translate(rightThighM, glm::vec3(0.0f, -0.3f, 0.0f));
        ourShader.setMat4("model", glm::scale(rightThighM, glm::vec3(0.35f, 0.6f, 0.35f)));
        ourShader.setVec3("objectColor", cLowerLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 rightCalfM = glm::translate(rightThighM, glm::vec3(0.0f, -0.3f, 0.0f));
        rightCalfM = glm::rotate(rightCalfM, kneeSwing, glm::vec3(1.0f, 0.0f, 0.0f));
        rightCalfM = glm::translate(rightCalfM, glm::vec3(0.0f, -0.35f, 0.0f));
        ourShader.setMat4("model", glm::scale(rightCalfM, glm::vec3(0.3f, 0.7f, 0.3f)));
        ourShader.setVec3("objectColor", cLowerLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glm::mat4 rightFootM = glm::translate(rightCalfM, glm::vec3(0.0f, -0.425f, 0.1f));
        ourShader.setMat4("model", glm::scale(rightFootM, glm::vec3(0.32f, 0.15f, 0.5f)));
        ourShader.setVec3("objectColor", cLowerLimbs); glDrawArrays(GL_TRIANGLES, 0, 36);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);

    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) robotYaw += robotTurnSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) robotYaw -= robotTurnSpeed * deltaTime;

    glm::vec3 localFront;
    localFront.x = sin(robotYaw);
    localFront.y = 0.0f;
    localFront.z = cos(robotYaw);
    localFront = glm::normalize(localFront);

    isMoving = false;
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) {
        robotGlobalPos += localFront * robotMoveSpeed * deltaTime;
        isMoving = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) {
        robotGlobalPos -= localFront * robotMoveSpeed * deltaTime;
        isMoving = true;
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) { float xpos = static_cast<float>(xposIn); float ypos = static_cast<float>(yposIn); if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; } float xoffset = xpos - lastX; float yoffset = lastY - ypos; lastX = xpos; lastY = ypos; camera.ProcessMouseMovement(xoffset, yoffset); }
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) { camera.ProcessMouseScroll(static_cast<float>(yoffset)); }
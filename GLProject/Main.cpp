#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700

#include "libs/glad_loader_docs.h"
#include "shader_program.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>

#include "Environment.h"
#include "TrafficSystem.h"
#include "Houses.h"
#include "arcade/ArcadeZone.h"
#include "KrustyKrab.h"
#include "interior/PineappleInterior.h"
#include "interior/SquidwardInterior.h"
#include "AudioSystem.h"

const glm::vec3 START_POS(0.0f, 7.0f, 78.0f);
UnderwaterCamera camera(START_POS);
float lastX = WINDOW_WIDTH / 2.0f;
float lastY = WINDOW_HEIGHT / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = static_cast<float>(xpos);
        lastY = static_cast<float>(ypos);
        firstMouse = false;
    }
    float xoffset = static_cast<float>(xpos) - lastX;
    float yoffset = lastY - static_cast<float>(ypos);
    lastX = static_cast<float>(xpos);
    lastY = static_cast<float>(ypos);
    camera.processMouse(xoffset, yoffset);
}

int main()
{
    if (!glfwInit())
        return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Bikini Bottom - Underwater 3D", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_PROGRAM_POINT_SIZE);

    AudioSystem audio;
    if (audio.init())
    {
        audio.playOceanLoop("assets/audio/ocean_waves.mp3", 0.30f);
        audio.playBubblesLoop("assets/audio/Bubbles.mp3", 0.14f);
    }

    // shaderFilePaths
    // إذا عدّلنا المسارات لازم تطابق الملفات ضمن مجلد الشيدرز المنسوخ جنب البرنامج.
    ShaderProgram bgShader("shaders/water_bg.vert", "shaders/water_bg.frag");
    ShaderProgram envShader("shaders/env_underwater.vert", "shaders/env_underwater.frag");
    ShaderProgram rayShader("shaders/god_rays.vert", "shaders/god_rays.frag");
    ShaderProgram bubbleShader("shaders/bubbles.vert", "shaders/bubbles.frag");

    // shaderLoadErrors
    // إذا فشل أي زوج من الشيدرز منوقف التشغيل بدل ما نكمل ببرنامج غير صالح.
    bool shaderError = false;
    if (bgShader.getError()) { std::cerr << "Failed to load/compile water background shaders." << std::endl; shaderError = true; }
    if (envShader.getError()) { std::cerr << "Failed to load/compile underwater environment shaders." << std::endl; shaderError = true; }
    if (rayShader.getError()) { std::cerr << "Failed to load/compile God Rays shaders." << std::endl; shaderError = true; }
    if (bubbleShader.getError()) { std::cerr << "Failed to load/compile bubbles shaders." << std::endl; shaderError = true; }
    if (shaderError) { glfwTerminate(); return -1; }

    // shaderProgramHandles
    // إذا عدّلنا الربط لازم تضل البرامج متوافقة مع استدعاءات الرسم والـ uniforms الموجودة.
    GLuint bgProgram = bgShader.getProgram();
    GLuint envProgram = envShader.getProgram();
    GLuint rayProgram = rayShader.getProgram();
    GLuint bubbleProgram = bubbleShader.getProgram();

    float bgVerts[] = {
        -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f};
    unsigned int bgVAO, bgVBO;
    glGenVertexArrays(1, &bgVAO);
    glGenBuffers(1, &bgVBO);
    glBindVertexArray(bgVAO);
    glBindBuffer(GL_ARRAY_BUFFER, bgVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(bgVerts), bgVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    BikiniBottomEnv env;
    env.init(100, 3.5f);

    TrafficSystem traffic;
    traffic.init();

    ConchStreetHouses houses;
    houses.setHouseScale(UnderwaterCamera::HOUSE_SCALE);
    houses.init();

    glm::vec3 pineappleCenter = UnderwaterCamera::getScaledHouseCenter(2);
    float pineappleRadius = 6.4f * UnderwaterCamera::HOUSE_SCALE;
    float pineappleHeight = 7.4f * UnderwaterCamera::HOUSE_SCALE;
    PineappleInterior pineappleInterior(pineappleCenter, pineappleRadius, pineappleHeight);
    pineappleInterior.init();

    glm::vec3 squidCenter = glm::vec3(0.0f, 0.0f, -18.0f);
    float squidRadius = 6.2f * UnderwaterCamera::HOUSE_SCALE;
    float squidHeight = 17.5f * UnderwaterCamera::HOUSE_SCALE;
    SquidwardInterior squidInterior(squidCenter, squidRadius, squidHeight);
    squidInterior.init();

    float rayVerts[] = {
        -4.0f, 78.0f, 0.0f, 1.0f,
        4.0f, 78.0f, 0.0f, 1.0f,
        16.0f, 0.0f, 0.0f, 0.0f,

        -4.0f, 78.0f, 0.0f, 1.0f,
        16.0f, 0.0f, 0.0f, 0.0f,
        -16.0f, 0.0f, 0.0f, 0.0f};

    ArcadeZone arcade(glm::vec2(88.0f, -30.0f));
    arcade.init(env.getHeight(88.0f, -30.0f));

    KrustyKrabWoodShell krustyKrab(glm::vec3(0.0f, 0.0f, 44.0f));
    krustyKrab.init(env.getHeight(0.0f, 44.0f));

    unsigned int rayVAO, rayVBO;
    glGenVertexArrays(1, &rayVAO);
    glGenBuffers(1, &rayVBO);
    glBindVertexArray(rayVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rayVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(rayVerts), rayVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    struct RaySpot
    {
        float x, z, rotY, tilt, phase;
    };
    RaySpot rays[] = {
        {-62.0f, -25.0f, 0.25f, 22.0f, 0.0f},
        {-34.0f, -18.0f, 0.10f, 15.0f, 0.9f},
        {-12.0f, -15.0f, -0.08f, 8.0f, 1.8f},
        {4.0f, -20.0f, 0.05f, -4.0f, 2.7f},
        {22.0f, -22.0f, 0.12f, -12.0f, 3.6f},
        {48.0f, -14.0f, -0.18f, -18.0f, 4.5f},
        {0.0f, 22.0f, 0.08f, 10.0f, 5.4f}};

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        audio.update();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // زر F للتبديل بين وضع المشي على الأرض والطيران الحر
        static bool fPressed = false;
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !fPressed)
        {
            camera.WalkMode = !camera.WalkMode;
            fPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE)
            fPressed = false;

        // زر R لترجيع الكاميرا لنقطة البداية
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        {
            camera.Position = START_POS;
            camera.Yaw = -90.0f;
            camera.Pitch = -2.0f;
            camera.processMouse(0.0f, 0.0f);
        }

        // زر O لفتح أو إغلاق باب البيت القريب منك
        static bool oPressed = false;
        bool oNow = glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS;
        if (oNow && !oPressed)
        {
            int nearHouse = camera.getNearestHouseDoor();
            if (nearHouse != -1)
            {
                camera.HouseDoorOpen[nearHouse] = !camera.HouseDoorOpen[nearHouse];
                std::cout << (camera.HouseDoorOpen[nearHouse] ? "تم فتح باب البيت!" : "تم إغلاق باب البيت!") << std::endl;
                audio.playOneShot(camera.HouseDoorOpen[nearHouse]
                                      ? "assets/audio/door_open.mp3"
                                      : "assets/audio/door_close.mp3",
                                  0.85f);
            }
        }
        oPressed = oNow;

        // زر L لإعادة إطلاق الصاروخ بمسار Sine Wave من القاعدة
        static bool lPressed = false;
        bool lNow = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
        if (lNow && !lPressed)
        {
            arcade.triggerLaunch();
        }
        lPressed = lNow;

        // زر Shift لمضاعفة سرعة الحركة بشكل أكبر
        camera.Speed = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 95.0f : 45.0f;

        float groundY = env.getHeight(camera.Position.x, camera.Position.z);
        camera.processKeyboard(window, deltaTime, groundY, currentFrame);

        traffic.update(deltaTime);

        // تصادم اللاعب مع السيارات والمشاة
        if (camera.WalkMode)
        {
            traffic.checkPlayerHit(camera.Position.x, camera.Position.z);
        }

        // تصادم اللاعب مع منصة الصاروخ والدولاب المائي (الملاهي)
        camera.Position = arcade.resolveCollision(camera.Position, 2.0f);

        arcade.update(deltaTime);

        // يعتمد على مكان الكاميرا فقط حتى لا تختفي التفاصيل عند إغلاق الباب من الداخل
        bool insidePineapple = pineappleInterior.isInside(camera.Position);
        bool insideSquidward = !insidePineapple && squidInterior.isInside(camera.Position);
        bool insideAnyHouse = insidePineapple || insideSquidward;

        audio.setAmbientVolumes(insideAnyHouse ? 0.05f : 0.30f,
                                insideAnyHouse ? 0.03f : 0.14f);

        if (insidePineapple)
        {
            glClearColor(0.32f, 0.21f, 0.10f, 1.0f);
        }
        else if (insideSquidward)
        {
            glClearColor(0.14f, 0.22f, 0.27f, 1.0f);
        }
        else
        {
            glClearColor(0.043f, 0.169f, 0.275f, 1.0f);
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int winW, winH;
        glfwGetFramebufferSize(window, &winW, &winH);
        if (winH == 0)
            winH = 1;

        glm::mat4 model(1.0f);
        glm::mat4 view = camera.getViewMatrix();
        glm::mat4 perspective = glm::perspective(glm::radians(75.0f), (float)winW / (float)winH, 0.25f, 500.0f);

        pineappleInterior.update(deltaTime, camera.HouseDoorOpen[2]);

        if (insidePineapple)
        {
            glUseProgram(envProgram);
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "perspective"), 1, GL_FALSE, glm::value_ptr(perspective));
            glUniform1f(glGetUniformLocation(envProgram, "time"), currentFrame);
            glUniform1f(glGetUniformLocation(envProgram, "alpha"), 1.0f);

            int interiorLoc = glGetUniformLocation(envProgram, "interiorLight");
            if (interiorLoc >= 0)
                glUniform1f(interiorLoc, 1.0f);

            pineappleInterior.draw(envProgram, camera.HouseDoorOpen[2], camera.Position);
        }
        else if (insideSquidward)
        {
            glUseProgram(envProgram);
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "perspective"), 1, GL_FALSE, glm::value_ptr(perspective));
            glUniform1f(glGetUniformLocation(envProgram, "time"), currentFrame);
            glUniform1f(glGetUniformLocation(envProgram, "alpha"), 1.0f);

            int interiorLoc = glGetUniformLocation(envProgram, "interiorLight");
            if (interiorLoc >= 0)
                glUniform1f(interiorLoc, 1.0f);

            squidInterior.draw(envProgram);
        }
        else
        {
            // 0. خلفية البحر المتدرّجة مع تموّجات السطح
            glDisable(GL_DEPTH_TEST);
            glUseProgram(bgProgram);
            glUniform1f(glGetUniformLocation(bgProgram, "time"), currentFrame);
            glBindVertexArray(bgVAO);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glEnable(GL_DEPTH_TEST);

            // 1. البيئة والبيوت والسيارات ومنطقة الملاهي ومطعم سلطع برغر
            glUseProgram(envProgram);
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(envProgram, "perspective"), 1, GL_FALSE, glm::value_ptr(perspective));
            glUniform1f(glGetUniformLocation(envProgram, "time"), currentFrame);
            glUniform1f(glGetUniformLocation(envProgram, "alpha"), 1.0f);

            int interiorLoc = glGetUniformLocation(envProgram, "interiorLight");
            if (interiorLoc >= 0)
                glUniform1f(interiorLoc, 0.0f);

            env.draw();
            houses.draw(envProgram, camera.HouseDoorOpen, deltaTime, false);

            // رسم داخل بيت سبونج بوب من الخارج فقط إذا كان الباب مفتوحاً
            if (camera.HouseDoorOpen[2])
            {
                pineappleInterior.draw(envProgram, camera.HouseDoorOpen[2], camera.Position);
            }

            traffic.draw(envProgram);
            arcade.draw(envProgram, model);
            krustyKrab.draw(envProgram);

            // 2. أشعة الشمس المائلة تحت الماء (God Rays)
            glDepthMask(GL_FALSE);
            glUseProgram(rayProgram);
            glUniformMatrix4fv(glGetUniformLocation(rayProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(rayProgram, "perspective"), 1, GL_FALSE, glm::value_ptr(perspective));
            glUniform1f(glGetUniformLocation(rayProgram, "time"), currentFrame);
            glBindVertexArray(rayVAO);

            for (const auto &r : rays)
            {
                glm::mat4 rm(1.0f);
                rm = glm::translate(rm, glm::vec3(r.x, 0.0f, r.z));
                rm = glm::rotate(rm, r.rotY, glm::vec3(0.0f, 1.0f, 0.0f));
                rm = glm::rotate(rm, glm::radians(r.tilt), glm::vec3(0.0f, 0.0f, 1.0f));
                glUniformMatrix4fv(glGetUniformLocation(rayProgram, "model"), 1, GL_FALSE, glm::value_ptr(rm));
                glUniform1f(glGetUniformLocation(rayProgram, "rayPhase"), r.phase);
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
            glDepthMask(GL_TRUE);

            // 3. الفقاعات
            glUseProgram(bubbleProgram);
            glUniformMatrix4fv(glGetUniformLocation(bubbleProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(bubbleProgram, "perspective"), 1, GL_FALSE, glm::value_ptr(perspective));
            glUniform1f(glGetUniformLocation(bubbleProgram, "time"), currentFrame);

            env.drawBubbles();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    audio.shutdown();

    glDeleteVertexArrays(1, &bgVAO);
    glDeleteBuffers(1, &bgVBO);
    glDeleteVertexArrays(1, &rayVAO);
    glDeleteBuffers(1, &rayVBO);
    glDeleteProgram(bgProgram);
    glDeleteProgram(envProgram);
    glDeleteProgram(rayProgram);
    glDeleteProgram(bubbleProgram);
    glfwTerminate();
    return 0;
}
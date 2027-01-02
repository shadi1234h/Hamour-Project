#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700

#include "libs/glad_loader_docs.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>

#include "Environment.h"
#include "KrustyPlazaZone.h"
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
bool krustyDoorOpen = false;

// 0. شيدر خلفية البحر المتدرّجة مع تموّجات سطح الماء
const char *bgVSrc = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
out vec2 uv;
void main() {
    uv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.9999, 1.0);
}
)";

const char *bgFSrc = R"(
#version 330 core
in vec2 uv;
uniform float time;
out vec4 FragColor;

void main() {
    vec2 center = vec2(0.48, 0.92);
    vec2 d = (uv - center) * vec2(0.95, 1.35);
    float dist = length(d);

    float ripple1 = sin(uv.x * 22.0 + time * 1.1) * cos(uv.y * 30.0 - time * 0.7);
    float ripple2 = cos(uv.x * 35.0 - time * 0.9) * sin(uv.y * 18.0 + time * 0.8);
    float surfaceMask = smoothstep(0.68, 0.99, uv.y);
    float surfaceSparkle = smoothstep(0.2, 1.0, (ripple1 + ripple2) * 0.5 + 0.5) * surfaceMask * 0.35;

    vec3 deepAbyss   = vec3(0.043, 0.169, 0.275);
    vec3 midOcean    = vec3(0.110, 0.431, 0.549);
    vec3 surfaceGlow = vec3(0.294, 0.765, 0.835);

    float glow = smoothstep(1.05, 0.0, dist);
    vec3 col = mix(deepAbyss, midOcean, smoothstep(0.0, 0.82, uv.y));
    col = mix(col, surfaceGlow, glow * 0.72);
    col += vec3(0.45, 0.90, 0.95) * surfaceSparkle;

    FragColor = vec4(col, 1.0);
}
)";

// 1. شيدر البيئة والبيوت (إضاءة شمسية مائية + Caustics + عمق فيروزي)
const char *vSrc = R"(
#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 vertexColor;

uniform mat4 model, view, perspective;
out vec3 color;
out vec3 worldPos;
out float dist;

void main() {
    color = vertexColor;
    vec4 wp = model * vec4(pos, 1.0);
    worldPos = wp.xyz;
    vec4 viewPos = view * wp;
    dist = length(viewPos.xyz);
    gl_Position = perspective * viewPos;
}
)";

const char *fSrc = R"(
#version 330 core
in vec3 color;
in vec3 worldPos;
in float dist;

uniform float time;
uniform float alpha = 1.0;
uniform float interiorLight = 0.0;
out vec4 FragColor;

void main() {
    vec3 dx = dFdx(worldPos);
    vec3 dy = dFdy(worldPos);
    vec3 rawNormal = cross(dx, dy);
    float nLen = length(rawNormal);
    vec3 normal = (nLen > 0.0001) ? (rawNormal / nLen) : vec3(0.0, 1.0, 0.0);

    vec3 lightDir = normalize(vec3(0.18, 1.0, 0.25));
    float diff = max(dot(normal, lightDir), 0.48);

    if (interiorLight > 0.5) {
        vec3 warm = color * vec3(1.35, 1.22, 1.02);
        FragColor = vec4(clamp(warm, 0.0, 1.0), alpha);
        return;
    }

    float caustics = 0.0;
    if (worldPos.y < 3.5) {
        float w1 = sin(worldPos.x * 0.26 + time * 1.3) * cos(worldPos.z * 0.22 + time * 1.0);
        float w2 = sin((worldPos.x * 0.19 - worldPos.z * 0.28) - time * 0.85);
        float w3 = cos((worldPos.x + worldPos.z) * 0.15 + time * 1.15);
        float pattern = (w1 + w2 + w3) / 3.0;
        caustics = smoothstep(0.15, 0.85, pattern) * 0.34;
    }

    vec3 waterAbsorption = vec3(0.42, 0.84, 0.96);
    float absorbFactor = clamp(dist * 0.0038, 0.05, 0.72);
    vec3 underwaterColor = mix(color, color * waterAbsorption, absorbFactor);

    vec3 waterTint = vec3(0.110, 0.431, 0.549);
    float tintStrength = clamp(dist * 0.0032, 0.06, 0.42);
    vec3 litColor = mix(underwaterColor, waterTint, tintStrength) * (diff + caustics);

    float heightFactor = clamp((worldPos.y + 4.0) / 45.0, 0.0, 1.0);
    vec3 abyssBlue   = vec3(0.043, 0.169, 0.275);
    vec3 midOcean    = vec3(0.110, 0.431, 0.549);
    vec3 surfaceGlow = vec3(0.294, 0.765, 0.835);

    vec3 fogColor = mix(abyssBlue, midOcean, smoothstep(0.0, 0.55, heightFactor));
    fogColor = mix(fogColor, surfaceGlow, smoothstep(0.50, 1.0, heightFactor));

    float fogFactor = clamp(exp(-0.0056 * dist), 0.0, 1.0);
    FragColor = vec4(mix(fogColor, litColor, fogFactor), alpha);
}
)";

// 2. شيدر أشعة الشمس المائلة تحت الماء (God Rays)
const char *rVSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in float aAlpha;

uniform mat4 model, view, perspective;
out float vAlpha;

void main() {
    vAlpha = aAlpha;
    gl_Position = perspective * view * model * vec4(aPos, 1.0);
}
)";

const char *rFSrc = R"(
#version 330 core
in float vAlpha;
uniform float time;
uniform float rayPhase;
out vec4 FragColor;

void main() {
    float shimmer = 0.72 + 0.28 * sin(time * 0.85 + rayPhase);
    vec3 rayColor = vec3(0.38, 0.88, 0.94);
    FragColor = vec4(rayColor, vAlpha * 0.16 * shimmer);
}
)";

// 3. شيدر الفقاعات المتصاعدة
const char *bVSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 view, perspective;
uniform float time;
void main() {
    vec3 p = aPos;
    p.y = mod(p.y + time * 2.5, 45.0);
    p.x += sin(time * 1.5 + aPos.z) * 0.6;
    gl_Position = perspective * view * vec4(p, 1.0);
    gl_PointSize = 6.5;
}
)";

const char *bFSrc = R"(
#version 330 core
out vec4 FragColor;
void main() {
    vec2 c = gl_PointCoord - vec2(0.5);
    float d = length(c);
    if (d > 0.5) discard;
    float rim = smoothstep(0.28, 0.5, d);
    FragColor = vec4(0.68, 0.94, 0.98, 0.35 + rim * 0.5);
}
)";

void checkShader(GLuint shader, const char *type)
{
    GLint success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "ERROR::SHADER::" << type << "::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }
}

GLuint buildProgram(const char *vCode, const char *fCode)
{
    GLuint v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &vCode, nullptr);
    glCompileShader(v);
    checkShader(v, "VERTEX");

    GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(f, 1, &fCode, nullptr);
    glCompileShader(f);
    checkShader(f, "FRAGMENT");

    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);

    GLint success;
    char infoLog[512];
    glGetProgramiv(p, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(p, 512, nullptr, infoLog);
        std::cerr << "ERROR::PROGRAM::LINKING_FAILED\n"
                  << infoLog << std::endl;
    }

    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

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
    glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);

    GLFWwindow *window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Bikini Bottom - Underwater 3D", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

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

    GLuint bgProgram = buildProgram(bgVSrc, bgFSrc);
    GLuint envProgram = buildProgram(vSrc, fSrc);
    GLuint rayProgram = buildProgram(rVSrc, rFSrc);
    GLuint bubbleProgram = buildProgram(bVSrc, bFSrc);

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

    BikiniBottomTraffic traffic;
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

    KrustyPlazaZone krustyPlaza(glm::vec3(0.0f, 0.0f, 44.0f), glm::vec3(0.0f, 0.0f, 12.0f));
    krustyPlaza.init(env.getHeight(0.0f, 44.0f));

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

        // زر M لإظهار أو إخفاء مؤشر الماوس (فك القفل)
        static bool mPressed = false;
        static bool cursorLocked = true;
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS && !mPressed)
        {
            cursorLocked = !cursorLocked;
            glfwSetInputMode(window, GLFW_CURSOR, cursorLocked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
            firstMouse = true;
            mPressed = true;
        }
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_RELEASE)
            mPressed = false;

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

        // زر O لفتح أو إغلاق باب البيت القريب أو باب مقرمش سلطع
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
            else if (krustyKrab.isNearDoor(camera.Position))
            {
                krustyDoorOpen = !krustyDoorOpen;
                std::cout << (krustyDoorOpen ? "تم فتح باب سلطع برغر!" : "تم إغلاق باب سلطع برغر!") << std::endl;
                audio.playOneShot(krustyDoorOpen ? "assets/audio/door_open.mp3" : "assets/audio/door_close.mp3", 0.85f);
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

        // سرعة هادئة ومناسبة للمشي (Shift للركض)
        camera.Speed = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 28.0f : 14.0f;

        float groundY = env.getHeight(camera.Position.x, camera.Position.z);
        camera.processKeyboard(window, deltaTime, groundY, currentFrame);

        // تصادم اللاعب مع السيارات والمشاة
        if (camera.WalkMode)
        {
            traffic.checkPlayerHit(camera.Position.x, camera.Position.z);
        }

        // تصادم اللاعب مع منصة الصاروخ والدولاب المائي (الملاهي)
        camera.Position = arcade.resolveCollision(camera.Position, 2.0f);

        // تصادم اللاعب مع جدران مطعم مقرمش سلطع (يسمح بالدخول من الباب المفتوح فقط)
        camera.Position = krustyKrab.resolveCollision(camera.Position, 1.4f, krustyDoorOpen);
        
        camera.Position = krustyPlaza.resolveCollision(camera.Position, 1.4f);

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
        glm::mat4 perspective = glm::perspective(glm::radians(80.0f), (float)winW / (float)winH, 0.25f, 500.0f);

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

            // 1. البيئة والبيوت والسيارات ومنطقة الملاهي ومطعم مقرمش سلطع وساحته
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

            if (camera.HouseDoorOpen[2])
            {
                pineappleInterior.draw(envProgram, camera.HouseDoorOpen[2], camera.Position);
            }

            traffic.draw(envProgram, deltaTime);
            arcade.draw(envProgram, model);
            krustyPlaza.draw(envProgram);
            krustyKrab.draw(envProgram, krustyDoorOpen, deltaTime);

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
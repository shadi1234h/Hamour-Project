#pragma once
#include "libs/glad_loader_docs.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <iostream>

// ==========================================================
// البيئة + التضاريس + الكاميرا + التصادم + قناديل البحر الشفافة
// ==========================================================

class UnderwaterCamera {
public:
    static constexpr float HOUSE_SCALE = 1.35f;
    static constexpr float STREET_CENTER_X = 0.0f;
    static constexpr float STREET_CENTER_Z = -18.0f;

    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    float Yaw;
    float Pitch;
    float Speed;
    float Sensitivity;
    bool WalkMode;          // true = مشي على الأرض، false = طيران حر
    bool HouseDoorOpen[3] = { false, false, false }; // 0: بسيط، 1: شفيق، 2: سبونج بوب
    float WallFlash;
    double LastLogTime;

    UnderwaterCamera(glm::vec3 startPos = glm::vec3(0.0f, 7.0f, 78.0f))
        : Position(startPos), Front(glm::vec3(0.0f, 0.0f, -1.0f)),
          Up(glm::vec3(0.0f, 1.0f, 0.0f)), Yaw(-90.0f), Pitch(-2.0f),
          Speed(22.0f), Sensitivity(0.12f), WalkMode(true),
          WallFlash(0.0f), LastLogTime(-10.0) {
        updateVectors();
    }

    static glm::vec2 scaleAroundStreet(float x, float z, float scale = HOUSE_SCALE) {
        return glm::vec2(
            STREET_CENTER_X + (x - STREET_CENTER_X) * scale,
            STREET_CENTER_Z + (z - STREET_CENTER_Z) * scale
        );
    }

    static glm::vec3 getScaledHouseCenter(int index, float scale = HOUSE_SCALE) {
        static const float baseX[3] = { -28.0f, 0.0f, 28.0f };
        glm::vec2 xz = scaleAroundStreet(baseX[index], -18.0f, scale);
        return glm::vec3(xz.x, 0.0f, xz.y);
    }

    glm::mat4 getViewMatrix() const {
        return glm::lookAt(Position, Position + Front, Up);
    }

    bool blocksMovement(float oldX, float oldZ, float newX, float newZ, const char** blockedName = nullptr) const {
        struct Round { const char* name; float x, z, r, doorHalf; };

        const float playerRadius = 1.8f; // هامش أمان عشان الكاميرا ما تخترق الجدار من برّا أو من جوا
        const glm::vec2 c0 = scaleAroundStreet(-28.0f, -18.0f);
        const glm::vec2 c1 = scaleAroundStreet(  0.0f, -18.0f);
        const glm::vec2 c2 = scaleAroundStreet( 28.0f, -18.0f);

        const Round houses[3] = {
            { "بيت بسيط",     c0.x, c0.y, 6.8f * HOUSE_SCALE, 3.2f * HOUSE_SCALE },
            { "بيت شفيق",       c1.x, c1.y, 6.0f * HOUSE_SCALE, 2.8f * HOUSE_SCALE },
            { "بيت سبونج بوب", c2.x, c2.y, 6.4f * HOUSE_SCALE, 3.0f * HOUSE_SCALE }
        };

        for (int i = 0; i < 3; i++) {
            const auto& b = houses[i];
            float dOld = std::hypot(oldX - b.x, oldZ - b.z);
            float dNew = std::hypot(newX - b.x, newZ - b.z);
            bool inDoorZone = std::fabs(newX - b.x) <= b.doorHalf && newZ > b.z;

            float outerR = b.r + playerRadius; // حد الدخول من برّا
            float innerR = b.r - playerRadius; // حد الاصطدام بالجدار من جوا

            if (dOld >= outerR && dNew < outerR) {
                if (!(inDoorZone && HouseDoorOpen[i])) {
                    if (blockedName) *blockedName = b.name;
                    return true;
                }
            }

            if (dOld <= innerR && dNew > innerR) {
                if (!(inDoorZone && HouseDoorOpen[i])) {
                    if (blockedName) *blockedName = b.name;
                    return true;
                }
            }
        }

        // تصادم مع دفة الباب نفسها لما يكون مفتوح (90 درجة للأمام)
        const float doorWidth[3] = { 0.0f, 3.1f * HOUSE_SCALE, 3.9f * HOUSE_SCALE };
        const float doorBaseHingeX[3] = { -28.0f, -1.55f, 28.0f - 1.95f };
        const float doorBaseHingeZ[3] = { -18.0f, -18.0f + 6.32f, -18.0f + 6.58f };

        for (int i = 1; i <= 2; i++) {
            if (!HouseDoorOpen[i]) continue;

            glm::vec2 hinge = scaleAroundStreet(doorBaseHingeX[i], doorBaseHingeZ[i]);
            float minX = hinge.x - 0.3f * HOUSE_SCALE - playerRadius;
            float maxX = hinge.x + 0.3f * HOUSE_SCALE + playerRadius;
            float minZ = hinge.y - playerRadius;
            float maxZ = hinge.y + doorWidth[i] + playerRadius;

            bool wasIn  = (oldX > minX && oldX < maxX && oldZ > minZ && oldZ < maxZ);
            bool willIn = (newX > minX && newX < maxX && newZ > minZ && newZ < maxZ);

            if (willIn && !wasIn) {
                if (blockedName) *blockedName = (i == 1) ? "باب شفيق" : "باب سبونج بوب";
                return true;
            }
        }

        static const Round obstacles[] = {
            { "صخرة مرجانية", -64.0f,  48.0f, 9.0f, 0.0f },
            { "صخرة مرجانية",  62.0f,  48.0f, 9.5f, 0.0f },
            { "برج المدينة",  -58.0f, -68.0f, 5.0f, 0.0f },
            { "برج المدينة",  -42.0f, -72.0f, 4.4f, 0.0f },
            { "برج المدينة",   18.0f, -74.0f, 4.8f, 0.0f },
            { "برج المدينة",   44.0f, -70.0f, 5.2f, 0.0f },
            { "برج المدينة",   62.0f, -62.0f, 4.6f, 0.0f }
        };
        for (const auto& obs : obstacles) {
            float hitR = obs.r + playerRadius;
            bool was  = std::hypot(oldX - obs.x, oldZ - obs.z) < hitR;
            bool will = std::hypot(newX - obs.x, newZ - obs.z) < hitR;
            if (will && !was) {
                if (blockedName) *blockedName = obs.name;
                return true;
            }
        }

        return false;
    }

    int getNearestHouseDoor() const {
        const glm::vec2 d0 = scaleAroundStreet(-28.0f, -10.8f);
        const glm::vec2 d1 = scaleAroundStreet(  0.0f, -11.8f);
        const glm::vec2 d2 = scaleAroundStreet( 28.0f, -11.5f);
        const glm::vec2 doors[3] = { d0, d1, d2 };

        for (int i = 0; i < 3; i++) {
            if (std::hypot(Position.x - doors[i].x, Position.z - doors[i].y) < 8.5f * HOUSE_SCALE)
                return i;
        }
        return -1;
    }

    void triggerDoorFeedback(const char* name, double time) {
        WallFlash = 1.0f;
        if (time - LastLogTime > 0.8) {
            std::cout << "[باب مغلق / جدار] اضغط O أمام الباب لفتحه، أو لا يمكنك المرور عبر "
                      << (name ? name : "المبنى") << "!" << std::endl;
            LastLogTime = time;
        }
    }

    void processKeyboard(GLFWwindow* window, float deltaTime, float groundY, double time) {
        deltaTime = glm::clamp(deltaTime, 0.0f, 0.05f);
        WallFlash = glm::max(0.0f, WallFlash - deltaTime * 3.5f);

        float velocity = Speed * deltaTime;
        glm::vec3 flatFront(Front.x, 0.0f, Front.z);
        if (glm::length(flatFront) < 0.001f) flatFront = glm::vec3(0.0f, 0.0f, -1.0f);
        flatFront = WalkMode ? glm::normalize(flatFront) : Front;
        glm::vec3 right = glm::normalize(glm::cross(flatFront, Up));

        glm::vec3 move(0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    move += flatFront;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  move -= flatFront;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) move += right;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  move -= right;

        bool moving = false;
        if (glm::length(move) > 0.001f) {
            move = glm::normalize(move) * velocity;
            moving = true;

            float oldX = Position.x;
            float oldZ = Position.z;
            float nextX = glm::clamp(oldX + move.x, -300.0f, 300.0f);
            float nextZ = glm::clamp(oldZ + move.z, -300.0f, 300.0f);

            if (!WalkMode) {
                Position.x = nextX;
                Position.z = nextZ;
                Position.y += move.y;
            } else {
                const char* hitName = nullptr;
                if (!blocksMovement(oldX, oldZ, nextX, nextZ, &hitName)) {
                    Position.x = nextX;
                    Position.z = nextZ;
                } else {
                    bool moved = false;
                    if (std::fabs(nextX - oldX) > 0.001f && !blocksMovement(oldX, oldZ, nextX, oldZ, &hitName)) {
                        Position.x = nextX;
                        moved = true;
                    } else if (std::fabs(nextZ - oldZ) > 0.001f && !blocksMovement(oldX, oldZ, oldX, nextZ, &hitName)) {
                        Position.z = nextZ;
                        moved = true;
                    }
                    if (!moved) {
                        triggerDoorFeedback(hitName, time);
                    }
                }
            }
        }

        if (WalkMode) {
            float bob = moving ? sin(static_cast<float>(time) * 6.0f) * 0.12f : 0.0f;
            Position.y = groundY + 4.6f + bob;
        } else {
            if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) Position.y += velocity;
            if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS && Position.y > groundY + 1.5f) Position.y -= velocity;
        }
    }

    void processMouse(float xoffset, float yoffset) {
        Yaw += xoffset * Sensitivity;
        Pitch += yoffset * Sensitivity;
        if (Pitch > 89.0f) Pitch = 89.0f;
        if (Pitch < -89.0f) Pitch = -89.0f;
        updateVectors();
    }

private:
    void updateVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
    }
};

class BikiniBottomEnv {
private:
    unsigned int groundVAO, groundVBO, groundEBO;
    size_t groundIndexCount;

    unsigned int propsVAO, propsVBO;
    size_t propsVertexCount;

    unsigned int bubblesVAO, bubblesVBO;
    size_t bubblesCount;

    void addTri(std::vector<float>& verts, glm::vec3 a, glm::vec3 b, glm::vec3 c, float r, float g, float bl) {
        float v[] = {
            a.x, a.y, a.z, r, g, bl,
            b.x, b.y, b.z, r, g, bl,
            c.x, c.y, c.z, r, g, bl
        };
        verts.insert(verts.end(), std::begin(v), std::end(v));
    }

    void addQuad(std::vector<float>& verts, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4,
                 float r, float g, float b) {
        addTri(verts, p1, p2, p3, r, g, b);
        addTri(verts, p1, p3, p4, r, g, b);
    }

    void addBox(std::vector<float>& verts, glm::vec3 c, glm::vec3 sz, float r, float g, float b) {
        float hx = sz.x * 0.5f, hy = sz.y * 0.5f, hz = sz.z * 0.5f;
        addQuad(verts, c + glm::vec3(-hx, hy,  hz), c + glm::vec3( hx, hy,  hz), c + glm::vec3( hx, hy, -hz), c + glm::vec3(-hx, hy, -hz), r, g, b);
        addQuad(verts, c + glm::vec3(-hx, -hy,  hz), c + glm::vec3( hx, -hy,  hz), c + glm::vec3( hx, hy,  hz), c + glm::vec3(-hx, hy,  hz), r * 0.78f, g * 0.78f, b * 0.78f);
        addQuad(verts, c + glm::vec3( hx, -hy, -hz), c + glm::vec3(-hx, -hy, -hz), c + glm::vec3(-hx, hy, -hz), c + glm::vec3( hx, hy, -hz), r * 0.72f, g * 0.72f, b * 0.72f);
        addQuad(verts, c + glm::vec3(-hx, -hy, -hz), c + glm::vec3(-hx, -hy,  hz), c + glm::vec3(-hx, hy,  hz), c + glm::vec3(-hx, hy, -hz), r * 0.85f, g * 0.85f, b * 0.85f);
        addQuad(verts, c + glm::vec3( hx, -hy,  hz), c + glm::vec3( hx, -hy, -hz), c + glm::vec3( hx, hy, -hz), c + glm::vec3( hx, hy,  hz), r * 0.85f, g * 0.85f, b * 0.85f);
    }

    void addDisc(std::vector<float>& verts, glm::vec3 c, float rx, float rz, float h, int segs, float r, float g, float b) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 6.28318f / segs;
            float a2 = (i + 1) * 6.28318f / segs;
            glm::vec3 p1(c.x + cos(a1) * rx, c.y + h, c.z + sin(a1) * rz);
            glm::vec3 p2(c.x + cos(a2) * rx, c.y + h, c.z + sin(a2) * rz);
            addTri(verts, glm::vec3(c.x, c.y + h, c.z), p1, p2, r, g, b);
            glm::vec3 b1(p1.x, c.y, p1.z), b2(p2.x, c.y, p2.z);
            addQuad(verts, b1, b2, p2, p1, r * 0.75f, g * 0.75f, b * 0.75f);
        }
    }

    void addCylinder(std::vector<float>& verts, glm::vec3 base, float r0, float r1, float h, int segs, float r, float g, float b) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 6.28318f / segs;
            float a2 = (i + 1) * 6.28318f / segs;
            glm::vec3 b1 = base + glm::vec3(cos(a1) * r0, 0, sin(a1) * r0);
            glm::vec3 b2 = base + glm::vec3(cos(a2) * r0, 0, sin(a2) * r0);
            glm::vec3 t1 = base + glm::vec3(cos(a1) * r1, h, sin(a1) * r1);
            glm::vec3 t2 = base + glm::vec3(cos(a2) * r1, h, sin(a2) * r1);
            float shade = 0.80f + 0.20f * cos(a1);
            addQuad(verts, b1, b2, t2, t1, r * shade, g * shade, b * shade);
            addTri(verts, base + glm::vec3(0, h, 0), t1, t2, r * 1.05f, g * 1.05f, b * 1.05f);
        }
    }

    void addRockMound(std::vector<float>& verts, float x, float y, float z, float rx, float ry, float rz, float r, float g, float b) {
        int stacks = 5, slices = 8;
        auto pt = [&](int i, int j) {
            float la = 1.5708f * i / stacks;
            float lo = 6.28318f * j / slices;
            float bump = 0.85f + 0.22f * sin(lo * 3.0f + x) * cos(la * 2.0f);
            return glm::vec3(x + cos(la) * cos(lo) * rx * bump, y + sin(la) * ry * bump, z + cos(la) * sin(lo) * rz * bump);
        };
        for (int i = 0; i < stacks; i++) {
            for (int j = 0; j < slices; j++) {
                float shade = 0.65f + 0.35f * ((float)i / stacks);
                addQuad(verts, pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j), r * shade, g * shade, b * shade);
            }
        }
    }

    void addCoralBranch(std::vector<float>& verts, float x, float y, float z, float rad, float h, float r, float g, float b) {
        addCylinder(verts, glm::vec3(x, y, z), rad, rad * 0.72f, h, 7, r, g, b);
        addCylinder(verts, glm::vec3(x + rad * 0.5f, y + h * 0.45f, z), rad * 0.55f, rad * 0.35f, h * 0.58f, 6, r * 1.05f, g * 1.05f, b * 1.05f);
        addCylinder(verts, glm::vec3(x - rad * 0.4f, y + h * 0.55f, z + 0.25f), rad * 0.50f, rad * 0.30f, h * 0.45f, 6, r * 0.95f, g * 0.95f, b * 0.95f);
    }

    void addKelp(std::vector<float>& verts, float x, float y, float z, float h) {
        float w = 0.55f;
        glm::vec3 p1(x - w, y, z), p2(x + w, y, z);
        glm::vec3 p3(x + w * 0.75f, y + h * 0.35f, z + 0.6f), p4(x - w * 0.75f, y + h * 0.35f, z + 0.6f);
        glm::vec3 p5(x + w * 0.55f, y + h * 0.72f, z - 0.5f), p6(x - w * 0.55f, y + h * 0.72f, z - 0.5f);
        glm::vec3 top(x + 0.3f, y + h, z + 0.2f);
        addQuad(verts, p1, p2, p3, p4, 0.14f, 0.42f, 0.24f);
        addQuad(verts, p4, p3, p5, p6, 0.18f, 0.54f, 0.30f);
        addTri(verts, p6, p5, top, 0.26f, 0.68f, 0.36f);
    }

    void addSeaFlower(std::vector<float>& verts, float x, float y, float z, float size, float r, float g, float b) {
        addCylinder(verts, glm::vec3(x, y, z), size * 0.18f, size * 0.12f, size * 1.1f, 6, 0.20f, 0.55f, 0.32f);
        for (int i = 0; i < 5; i++) {
            float a = i * 6.28318f / 5.0f;
            addDisc(verts, glm::vec3(x + cos(a) * size * 0.45f, y + size * 1.1f, z + sin(a) * size * 0.45f), size * 0.35f, size * 0.35f, 0.18f, 6, r, g, b);
        }
        addDisc(verts, glm::vec3(x, y + size * 1.16f, z), size * 0.25f, size * 0.25f, 0.18f, 6, 0.96f, 0.88f, 0.35f);
    }

    void addCityTower(std::vector<float>& verts, float x, float y, float z, float r, float h) {
        addCylinder(verts, glm::vec3(x, y, z), r, r * 0.86f, h, 8, 0.16f, 0.32f, 0.42f);
        addBox(verts, glm::vec3(x - r * 0.9f, y + h * 0.6f, z), glm::vec3(r * 0.5f, h * 0.35f, r * 0.4f), 0.14f, 0.28f, 0.38f);
        addBox(verts, glm::vec3(x + r * 0.9f, y + h * 0.55f, z), glm::vec3(r * 0.5f, h * 0.35f, r * 0.4f), 0.14f, 0.28f, 0.38f);
    }

public:
    BikiniBottomEnv()
        : groundVAO(0), groundVBO(0), groundEBO(0), groundIndexCount(0),
          propsVAO(0), propsVBO(0), propsVertexCount(0),
          bubblesVAO(0), bubblesVBO(0), bubblesCount(0) {}

    float getHeight(float x, float z) const {
        float h = sin(x * 0.05f) * cos(z * 0.05f) * 0.45f;
        if (z < -55.0f) h += (-55.0f - z) * 0.08f;
        if (x < -55.0f) h += (-55.0f - x) * 0.04f;
        return h;
    }

    void init(int gridSize = 100, float spacing = 3.5f) {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
        float half = (gridSize * spacing) / 2.0f;

        for (int z = 0; z <= gridSize; z++) {
            for (int x = 0; x <= gridSize; x++) {
                float px = x * spacing - half;
                float pz = z * spacing - half;
                float py = getHeight(px, pz);

                vertices.push_back(px);
                vertices.push_back(py);
                vertices.push_back(pz);

                float ripple = 0.92f + 0.08f * sin(px * 0.18f + pz * 0.12f);
                vertices.push_back(0.68f * ripple);
                vertices.push_back(0.76f * ripple);
                vertices.push_back(0.68f * ripple);
            }
        }

        for (int z = 0; z < gridSize; z++) {
            for (int x = 0; x < gridSize; x++) {
                int tl = z * (gridSize + 1) + x;
                int tr = tl + 1;
                int bl = (z + 1) * (gridSize + 1) + x;
                int br = bl + 1;
                indices.push_back(tl); indices.push_back(bl); indices.push_back(tr);
                indices.push_back(tr); indices.push_back(bl); indices.push_back(br);
            }
        }

        groundIndexCount = indices.size();
        glGenVertexArrays(1, &groundVAO);
        glGenBuffers(1, &groundVBO);
        glGenBuffers(1, &groundEBO);
        glBindVertexArray(groundVAO);
        glBindBuffer(GL_ARRAY_BUFFER, groundVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, groundEBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);

        std::vector<float> propVerts;

        // 1. الشارع الرئيسي
        addQuad(propVerts, glm::vec3(-120.0f, 0.55f,  3.0f), glm::vec3( 140.0f, 0.55f,  3.0f),
                glm::vec3( 140.0f, 0.55f, 15.0f), glm::vec3(-120.0f, 0.55f, 15.0f), 0.25f, 0.34f, 0.38f);

        // 2. الأرصفة الجانبية
        addQuad(propVerts, glm::vec3(-120.0f, 0.58f, 1.8f), glm::vec3( 140.0f, 0.58f, 1.8f),
                glm::vec3( 140.0f, 0.58f, 3.0f), glm::vec3(-120.0f, 0.58f, 3.0f), 0.42f, 0.52f, 0.54f);
        addQuad(propVerts, glm::vec3(-120.0f, 0.58f, 15.0f), glm::vec3( 140.0f, 0.58f, 15.0f),
                glm::vec3( 140.0f, 0.58f, 16.2f), glm::vec3(-120.0f, 0.58f, 16.2f), 0.42f, 0.52f, 0.54f);

        // 3. الخطوط الصفراء المتقطعة بالوسط
        for (float sx = -115.0f; sx < 135.0f; sx += 12.0f) {
            addQuad(propVerts, glm::vec3(sx, 0.60f, 8.7f), glm::vec3(sx + 6.0f, 0.60f, 8.7f),
                    glm::vec3(sx + 6.0f, 0.60f, 9.3f), glm::vec3(sx, 0.60f, 9.3f), 0.85f, 0.78f, 0.42f);
        }

      float sidewalkEdgeZ = 1.0f; // حد التوقف قبل الرصيف (الرصيف يبدأ عند 1.8 والشارع عند 3.0)

        // 4. ممر بيت بسيط (ألواح خشبية) - تتوقف قبل الشارع
        glm::vec3 patrickPos = UnderwaterCamera::getScaledHouseCenter(0);
        glm::vec2 patrickDoor = UnderwaterCamera::scaleAroundStreet(-28.0f, -10.8f);
        float pStart = patrickDoor.y + 0.8f;
        float pStep = (sidewalkEdgeZ - pStart) / 3.0f;
        for (int i = 0; i < 4; i++) {
            float pz = pStart + i * pStep;
            addBox(propVerts, glm::vec3(patrickPos.x, 0.58f, pz), glm::vec3(3.4f, 0.16f, 1.15f), 0.36f, 0.30f, 0.24f);
        }

        // 5. ممر بيت شفيق (بلاط حجري) - يتوقف قبل الشارع
        glm::vec3 squidPos = UnderwaterCamera::getScaledHouseCenter(1);
        glm::vec2 squidDoor = UnderwaterCamera::scaleAroundStreet(0.0f, -11.8f);
        float sStart = squidDoor.y + 0.8f;
        float sStep = (sidewalkEdgeZ - sStart) / 3.0f;
        for (int i = 0; i < 4; i++) {
            float pz = sStart + i * sStep;
            addBox(propVerts, glm::vec3(squidPos.x, 0.58f, pz), glm::vec3(3.1f, 0.16f, 1.85f), 0.42f, 0.48f, 0.48f);
        }

        // 6. ممر بيت سبونج بوب (أحجار دائرية) - متمركزة مع الباب وتتوقف قبل الشارع
        glm::vec3 pineapplePos = UnderwaterCamera::getScaledHouseCenter(2);
        glm::vec2 pineappleDoor = UnderwaterCamera::scaleAroundStreet(28.0f, -11.5f);
        float stoneStartZ = pineappleDoor.y + 0.8f;
        float stoneEndZ = sidewalkEdgeZ - 0.6f; // حتى الحجر الإضافي (+0.7) ما يلمس الرصيف
        float stoneStep = (stoneEndZ - stoneStartZ) / 5.0f;
        for (int i = 0; i < 6; i++) {
            float pz = stoneStartZ + i * stoneStep;
            addDisc(propVerts, glm::vec3(pineapplePos.x + ((i % 2 == 0) ? -0.6f : 0.6f), 0.52f, pz), 1.35f, 0.92f, 0.15f, 9, 0.44f, 0.48f, 0.46f);
            if (i < 5) { // منع الحجر الثاني بالصف الأخير من الخروج للرصيف
                addDisc(propVerts, glm::vec3(pineapplePos.x + ((i % 2 == 0) ?  0.9f : -0.9f), 0.52f, pz + stoneStep * 0.5f), 0.95f, 0.70f, 0.14f, 8, 0.38f, 0.44f, 0.42f);
            }
        }
        // 7. أزهار بحرية صغيرة جنب الأبواب الثلاثة
        addSeaFlower(propVerts,  pineapplePos.x - 6.5f, 0.3f, pineappleDoor.y, 1.1f, 0.86f, 0.52f, 0.76f);
        addSeaFlower(propVerts,  pineapplePos.x + 6.2f, 0.3f, pineappleDoor.y - 0.3f, 1.2f, 0.92f, 0.78f, 0.32f);
        addSeaFlower(propVerts,  squidPos.x - 7.5f,     0.3f, squidDoor.y, 0.9f, 0.72f, 0.55f, 0.88f);
        addSeaFlower(propVerts,  patrickPos.x + 5.5f,   0.3f, patrickDoor.y, 1.0f, 0.90f, 0.55f, 0.35f);

        // 8. صخور المقدمة على الأطراف فقط
        addRockMound(propVerts, -64.0f, -0.5f, 48.0f, 10.0f, 4.5f, 8.5f, 0.14f, 0.24f, 0.30f);
        addRockMound(propVerts,  62.0f, -0.5f, 48.0f, 10.5f, 4.8f, 9.0f, 0.13f, 0.22f, 0.28f);

        addCoralBranch(propVerts, -62.0f, 3.0f, 47.0f, 0.9f, 4.5f, 0.85f, 0.42f, 0.24f);
        addKelp(propVerts, -60.0f, 2.0f, 49.0f, 8.0f);

        addCoralBranch(propVerts, 60.0f, 3.0f, 47.0f, 0.9f, 4.5f, 0.86f, 0.38f, 0.52f);
        addKelp(propVerts, 62.0f, 2.0f, 49.0f, 8.5f);

        // 9. أبراج المدينة البعيدة بالخلفية
        addCityTower(propVerts, -58.0f, getHeight(-58.0f, -68.0f), -68.0f, 4.2f, 18.0f);
        addCityTower(propVerts, -42.0f, getHeight(-42.0f, -72.0f), -72.0f, 3.6f, 14.0f);
        addCityTower(propVerts,  18.0f, getHeight( 18.0f, -74.0f), -74.0f, 4.0f, 16.5f);
        addCityTower(propVerts,  44.0f, getHeight( 44.0f, -70.0f), -70.0f, 4.5f, 20.0f);
        addCityTower(propVerts,  62.0f, getHeight( 62.0f, -62.0f), -62.0f, 3.8f, 15.0f);

        // 10. شعب مرجانية وطحالب خفيفة بالخلفية
        srand(24);
        for (int i = 0; i < 16; i++) {
            float cx = (rand() % 220) - 90.0f;
            float cz = (i % 2 == 0) ? (60.0f + (rand() % 20)) : (-56.0f - (rand() % 24));
            float cy = getHeight(cx, cz);
            float h = 3.0f + (rand() % 30) * 0.14f;
            float rad = 0.65f + (rand() % 8) * 0.07f;

            if (i % 4 == 0)      addCoralBranch(propVerts, cx, cy, cz, rad, h, 0.85f, 0.42f, 0.56f);
            else if (i % 4 == 1) addCoralBranch(propVerts, cx, cy, cz, rad, h, 0.90f, 0.58f, 0.24f);
            else if (i % 4 == 2) addCoralBranch(propVerts, cx, cy, cz, rad, h, 0.58f, 0.42f, 0.78f);
            else                 addKelp(propVerts, cx, cy, cz, h * 1.4f);
        }

        propsVertexCount = propVerts.size() / 6;
        glGenVertexArrays(1, &propsVAO);
        glGenBuffers(1, &propsVBO);
        glBindVertexArray(propsVAO);
        glBindBuffer(GL_ARRAY_BUFFER, propsVBO);
        glBufferData(GL_ARRAY_BUFFER, propVerts.size() * sizeof(float), propVerts.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);

        // 11. فقاعات متصاعدة
        std::vector<float> bubbleVerts;
        for (int i = 0; i < 220; i++) {
            float bx = (rand() % 220) - 90.0f;
            float by = (rand() % 45) + 1.0f;
            float bz = (rand() % 140) - 70.0f;
            bubbleVerts.push_back(bx);
            bubbleVerts.push_back(by);
            bubbleVerts.push_back(bz);
        }
        bubblesCount = bubbleVerts.size() / 3;
        glGenVertexArrays(1, &bubblesVAO);
        glGenBuffers(1, &bubblesVBO);
        glBindVertexArray(bubblesVAO);
        glBindBuffer(GL_ARRAY_BUFFER, bubblesVBO);
        glBufferData(GL_ARRAY_BUFFER, bubbleVerts.size() * sizeof(float), bubbleVerts.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    void draw() const {
        glBindVertexArray(groundVAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(groundIndexCount), GL_UNSIGNED_INT, 0);

        glBindVertexArray(propsVAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(propsVertexCount));
        glBindVertexArray(0);
    }

    void drawBubbles() const {
        glBindVertexArray(bubblesVAO);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(bubblesCount));
        glBindVertexArray(0);
    }

    ~BikiniBottomEnv() {
        glDeleteVertexArrays(1, &groundVAO);
        glDeleteBuffers(1, &groundVBO);
        glDeleteBuffers(1, &groundEBO);
        glDeleteVertexArrays(1, &propsVAO);
        glDeleteBuffers(1, &propsVBO);
        glDeleteVertexArrays(1, &bubblesVAO);
        glDeleteBuffers(1, &bubblesVBO);
    }
};

// ==========================================================
// قناديل البحر الشفافة الطايرة فقط
// ==========================================================

class BikiniBottomTraffic {
private:
    typedef std::vector<float> Verts;
    typedef glm::vec3 V3;

    struct Mesh { unsigned int vao = 0, vbo = 0; int count = 0; };
    Mesh jellies[3];    // قناديل البحر الشفافة (زهري، بنفسجي، سماوي)
    float clock = 0.0f;

    void addTri(Verts& v, V3 a, V3 b, V3 c, V3 col) {
        V3 p[3] = { a, b, c };
        for (const V3& q : p)
            v.insert(v.end(), { q.x, q.y, q.z, col.x, col.y, col.z });
    }

    void addQuad(Verts& v, V3 a, V3 b, V3 c, V3 d, V3 col) {
        addTri(v, a, b, c, col);
        addTri(v, a, c, d, col);
    }

    void addBlob(Verts& v, V3 c, V3 rad, V3 col, int st = 9, int sl = 14) {
        auto pt = [&](int i, int j) {
            float la = -1.5708f + 3.14159f * i / st, lo = 6.28318f * j / sl;
            return c + V3(cos(la) * cos(lo) * rad.x, sin(la) * rad.y, cos(la) * sin(lo) * rad.z);
        };
        for (int i = 0; i < st; i++)
            for (int j = 0; j < sl; j++)
                addQuad(v, pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j),
                        col * (0.82f + 0.18f * (float)i / st));
    }

    void buildJellyfish(Verts& v, V3 bellCol, V3 spotCol, V3 tentCol) {
        const int stacks = 9;
        const int slices = 18;
        const float radius = 1.28f;
        const float height = 1.05f;

        auto bellPt = [&](int i, int j) {
            float t = (float)i / stacks;
            float lat = t * 1.5708f;
            float lon = 6.28318f * j / slices;
            float ruffle = (i == 0) ? (1.0f + 0.07f * std::sin(lon * 6.0f)) : 1.0f;
            float r = std::cos(lat) * radius * ruffle;
            float y = std::sin(lat) * height;
            if (i == 0) y -= 0.08f * std::cos(lon * 6.0f);
            return V3(std::cos(lon) * r, y, std::sin(lon) * r);
        };

        for (int i = 0; i < stacks; i++) {
            float shade = 0.78f + 0.22f * ((float)i / stacks);
            for (int j = 0; j < slices; j++) {
                addQuad(v, bellPt(i, j), bellPt(i, j + 1), bellPt(i + 1, j + 1), bellPt(i + 1, j), bellCol * shade);
            }
        }

        addBlob(v, V3( 0.55f, 0.62f,  0.42f), V3(0.24f, 0.16f, 0.22f), spotCol, 6, 8);
        addBlob(v, V3(-0.62f, 0.50f,  0.28f), V3(0.22f, 0.15f, 0.20f), spotCol, 6, 8);
        addBlob(v, V3( 0.10f, 0.80f, -0.48f), V3(0.25f, 0.16f, 0.24f), spotCol, 6, 8);

        for (int k = 0; k < 6; k++) {
            float ang = k * 6.28318f / 6.0f;
            float bx = std::cos(ang) * 0.56f;
            float bz = std::sin(ang) * 0.56f;
            const int segs = 7;
            const float totalLen = 2.6f + (k % 2) * 0.55f;
            const float thick = 0.055f;
            for (int s = 0; s < segs; s++) {
                float t0 = (float)s / segs;
                float t1 = (float)(s + 1) / segs;
                float y0 = -t0 * totalLen;
                float y1 = -t1 * totalLen;
                float w0 = std::sin(t0 * 5.0f + k * 1.2f) * 0.22f * t0;
                float w1 = std::sin(t1 * 5.0f + k * 1.2f) * 0.22f * t1;
                V3 p0(bx + w0, y0, bz + w0 * 0.6f);
                V3 p1(bx + w1, y1, bz + w1 * 0.6f);
                float r0 = thick * (1.0f - t0 * 0.45f);
                addQuad(v, p0 + V3(-r0, 0, 0), p0 + V3(r0, 0, 0), p1 + V3(r0 * 0.85f, 0, 0), p1 + V3(-r0 * 0.85f, 0, 0), tentCol);
                addQuad(v, p0 + V3(0, 0, -r0), p0 + V3(0, 0, r0), p1 + V3(0, 0, r0 * 0.85f), p1 + V3(0, 0, -r0 * 0.85f), tentCol * 0.9f);
            }
        }
    }

    void upload(Mesh& m, const Verts& v) {
        m.count = static_cast<int>(v.size() / 6);
        glGenVertexArrays(1, &m.vao);
        glGenBuffers(1, &m.vbo);
        glBindVertexArray(m.vao);
        glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

    void drawAt(int modelLoc, const Mesh& m, const glm::mat4& mat) const {
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(mat));
        glBindVertexArray(m.vao);
        glDrawArrays(GL_TRIANGLES, 0, m.count);
    }

public:
    bool checkPlayerHit(float& camX, float& camZ) {
        (void)camX;
        (void)camZ;
        return false;
    }

    void init() {
        const V3 jBell[3] = { V3(0.98f, 0.50f, 0.80f), V3(0.70f, 0.48f, 0.98f), V3(0.38f, 0.86f, 0.98f) };
        const V3 jSpot[3] = { V3(0.82f, 0.18f, 0.56f), V3(0.46f, 0.18f, 0.80f), V3(0.14f, 0.58f, 0.84f) };
        const V3 jTent[3] = { V3(0.98f, 0.70f, 0.90f), V3(0.82f, 0.66f, 1.00f), V3(0.64f, 0.94f, 1.00f) };

        for (int i = 0; i < 3; i++) {
            Verts jv;
            buildJellyfish(jv, jBell[i], jSpot[i], jTent[i]);
            upload(jellies[i], jv);
        }
    }

    void draw(unsigned int program, float deltaTime) {
        float dt = glm::min(deltaTime, 0.05f);
        clock += dt;
        int modelLoc = glGetUniformLocation(program, "model");
        int alphaLoc = glGetUniformLocation(program, "alpha");

        struct JellyCfg { float cx, baseY, cz, rx, rz, speed, phase, scale; int meshIdx; };
        static const JellyCfg jCfg[6] = {
            { -18.0f, 18.0f, -12.0f, 12.0f,  8.0f, 0.22f, 0.0f, 1.05f, 0 },
            {  16.0f, 22.0f, -14.0f, 14.0f,  7.0f, 0.19f, 1.4f, 0.95f, 1 },
            {   2.0f, 25.0f, -20.0f, 16.0f,  9.0f, 0.16f, 2.8f, 1.15f, 2 },
            {  36.0f, 19.0f,   4.0f, 10.0f,  9.0f, 0.21f, 3.7f, 0.90f, 0 },
            { -42.0f, 21.0f,   2.0f, 11.0f, 10.0f, 0.18f, 4.9f, 1.00f, 2 },
            {   0.0f, 16.0f,  26.0f, 18.0f,  8.0f, 0.20f, 5.8f, 0.92f, 1 }
        };

        glDepthMask(GL_FALSE);
        glUniform1f(alphaLoc, 0.58f);

        for (const auto& j : jCfg) {
            float t = clock * j.speed + j.phase;
            float x = j.cx + std::cos(t) * j.rx;
            float z = j.cz + std::sin(t) * j.rz;
            float pulse = std::sin(clock * 2.4f + j.phase);
            float y = j.baseY + std::sin(clock * 0.9f + j.phase) * 2.4f + pulse * 0.35f;

            float sx = j.scale * (1.0f + pulse * 0.08f);
            float sy = j.scale * (1.0f - pulse * 0.07f);
            float sz = sx;

            glm::mat4 m = glm::translate(glm::mat4(1.0f), V3(x, y, z));
            m = glm::rotate(m, std::sin(clock * 0.7f + j.phase) * 0.15f, V3(0, 0, 1));
            m = glm::scale(m, V3(sx, sy, sz));
            drawAt(modelLoc, jellies[j.meshIdx], m);
        }

        glUniform1f(alphaLoc, 1.0f);
        glDepthMask(GL_TRUE);
        glBindVertexArray(0);
    }

    ~BikiniBottomTraffic() {
        for (int i = 0; i < 3; i++) {
            glDeleteVertexArrays(1, &jellies[i].vao);
            glDeleteBuffers(1, &jellies[i].vbo);
        }
    }
};
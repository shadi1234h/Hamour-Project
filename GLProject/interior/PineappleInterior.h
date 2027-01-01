#pragma once
#include "../libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>

class PineappleInterior {
private:
    glm::vec3 houseCenter;
    float roomRadius;
    float roomHeight;

    unsigned int roomVAO;
    unsigned int roomVBO;
    size_t roomVertexCount;

    unsigned int furnitureVAO;
    unsigned int furnitureVBO;
    size_t furnitureVertexCount;

    float doorAnimProgress;
    float pulseClock;

    void addTri(std::vector<float>& verts, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                float r, float g, float bl) {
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

    void addDoubleQuad(std::vector<float>& verts, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4,
                       float r, float g, float b) {
        addQuad(verts, p1, p2, p3, p4, r, g, b);
        addQuad(verts, p4, p3, p2, p1, r * 0.92f, g * 0.92f, b * 0.92f);
    }

    void addBox(std::vector<float>& verts, glm::vec3 center, glm::vec3 size,
                float r, float g, float b) {
        float hx = size.x * 0.5f, hy = size.y * 0.5f, hz = size.z * 0.5f;
        glm::vec3 p000 = center + glm::vec3(-hx, -hy,  hz);
        glm::vec3 p100 = center + glm::vec3( hx, -hy,  hz);
        glm::vec3 p110 = center + glm::vec3( hx,  hy,  hz);
        glm::vec3 p010 = center + glm::vec3(-hx,  hy,  hz);
        glm::vec3 p001 = center + glm::vec3(-hx, -hy, -hz);
        glm::vec3 p101 = center + glm::vec3( hx, -hy, -hz);
        glm::vec3 p111 = center + glm::vec3( hx,  hy, -hz);
        glm::vec3 p011 = center + glm::vec3(-hx,  hy, -hz);

        addQuad(verts, p000, p100, p110, p010, r, g, b);
        addQuad(verts, p101, p001, p011, p111, r * 0.85f, g * 0.85f, b * 0.85f);
        addQuad(verts, p001, p000, p010, p011, r * 0.90f, g * 0.90f, b * 0.90f);
        addQuad(verts, p100, p101, p111, p110, r * 0.90f, g * 0.90f, b * 0.90f);
        addQuad(verts, p010, p110, p111, p011, r * 1.05f, g * 1.05f, b * 1.05f);
        addQuad(verts, p001, p101, p100, p000, r * 0.75f, g * 0.75f, b * 0.75f);
    }

    void addCylinder(std::vector<float>& verts, glm::vec3 base, float rBottom, float rTop,
                     float height, int segs, float r, float g, float b) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 6.283185f / segs;
            float a2 = (i + 1) * 6.283185f / segs;
            glm::vec3 b1(base.x + cos(a1) * rBottom, base.y, base.z + sin(a1) * rBottom);
            glm::vec3 b2(base.x + cos(a2) * rBottom, base.y, base.z + sin(a2) * rBottom);
            glm::vec3 t1(base.x + cos(a1) * rTop, base.y + height, base.z + sin(a1) * rTop);
            glm::vec3 t2(base.x + cos(a2) * rTop, base.y + height, base.z + sin(a2) * rTop);
            float shade = 0.88f + 0.12f * cos(a1);
            addQuad(verts, b1, b2, t2, t1, r * shade, g * shade, b * shade);
            addTri(verts, base + glm::vec3(0.0f, height, 0.0f), t1, t2, r, g, b);
        }
    }

    void buildRoomGeometry(std::vector<float>& verts) {
        addCylinder(verts, glm::vec3(0.0f, 0.62f, 0.0f), roomRadius, roomRadius, 0.25f, 24,
                    0.66f, 0.44f, 0.22f);

        const int segs = 24;
        float wallR = roomRadius - 0.18f;
        float outerR = roomRadius + 0.25f;
        for (int i = 0; i < segs; i++) {
            float a1 = i * 6.283185f / segs;
            float a2 = (i + 1) * 6.283185f / segs;

            float mid = 0.5f * (a1 + a2);
            if (std::sin(mid) > 0.94f && std::fabs(std::cos(mid)) < 0.34f) {
                continue;
            }

            glm::vec3 ib1(cos(a1) * wallR, 0.85f, sin(a1) * wallR);
            glm::vec3 ib2(cos(a2) * wallR, 0.85f, sin(a2) * wallR);
            glm::vec3 it1(cos(a1) * wallR, roomHeight, sin(a1) * wallR);
            glm::vec3 it2(cos(a2) * wallR, roomHeight, sin(a2) * wallR);

            glm::vec3 ob1(cos(a1) * outerR, 0.85f, sin(a1) * outerR);
            glm::vec3 ob2(cos(a2) * outerR, 0.85f, sin(a2) * outerR);
            glm::vec3 ot1(cos(a1) * outerR, roomHeight, sin(a1) * outerR);
            glm::vec3 ot2(cos(a2) * outerR, roomHeight, sin(a2) * outerR);

            float stripe = (i % 2 == 0) ? 1.0f : 0.90f;
            float wr = 0.98f * stripe, wg = 0.78f * stripe, wb = 0.30f * stripe;

            addDoubleQuad(verts, ib2, ib1, it1, it2, wr, wg, wb);
            addDoubleQuad(verts, ob1, ob2, ot2, ot1, wr * 0.88f, wg * 0.88f, wb * 0.88f);
            addQuad(verts, it1, it2, ot2, ot1, wr * 0.96f, wg * 0.96f, wb * 0.96f);
        }

        addCylinder(verts, glm::vec3(0.0f, roomHeight, 0.0f), roomRadius + 0.15f, roomRadius + 0.15f, 0.30f, 24,
                    0.58f, 0.40f, 0.20f);

        addCylinder(verts, glm::vec3(0.0f, 0.87f, 0.5f), 2.35f, 2.35f, 0.06f, 20,
                    0.20f, 0.70f, 0.86f);
        addCylinder(verts, glm::vec3(0.0f, 0.89f, 0.5f), 1.35f, 1.35f, 0.05f, 16,
                    0.98f, 0.88f, 0.36f);
    }

    void buildFurnitureGeometry(std::vector<float>& verts) {
        addBox(verts, glm::vec3(-2.6f, 1.35f, -1.6f), glm::vec3(2.2f, 0.9f, 3.1f), 0.62f, 0.40f, 0.22f);
        addBox(verts, glm::vec3(-2.6f, 1.92f, -1.4f), glm::vec3(2.0f, 0.28f, 2.6f), 0.92f, 0.26f, 0.28f);
        addBox(verts, glm::vec3(-2.6f, 2.12f, -2.45f), glm::vec3(1.5f, 0.24f, 0.65f), 0.98f, 0.96f, 0.92f);

        addCylinder(verts, glm::vec3(0.2f, 0.88f, 0.4f), 0.95f, 1.15f, 0.95f, 14, 0.74f, 0.48f, 0.22f);
        addCylinder(verts, glm::vec3(0.2f, 1.85f, 0.4f), 0.16f, 0.16f, 0.75f, 8, 0.92f, 0.84f, 0.40f);
        addCylinder(verts, glm::vec3(0.2f, 2.55f, 0.4f), 0.48f, 0.25f, 0.55f, 10, 1.0f, 0.95f, 0.62f);

        addBox(verts, glm::vec3(2.7f, 1.45f, -1.5f), glm::vec3(1.7f, 1.1f, 1.2f), 0.42f, 0.30f, 0.22f);
        addBox(verts, glm::vec3(2.7f, 2.35f, -1.5f), glm::vec3(1.9f, 1.35f, 1.35f), 0.56f, 0.36f, 0.24f);
        addBox(verts, glm::vec3(2.7f, 2.38f, -0.80f), glm::vec3(1.35f, 0.92f, 0.12f), 0.42f, 0.88f, 1.0f);

        addBox(verts, glm::vec3(3.2f, 1.75f, 1.5f), glm::vec3(1.1f, 1.8f, 1.6f), 0.70f, 0.44f, 0.22f);

        addCylinder(verts, glm::vec3(-3.3f, 0.88f, 1.8f), 0.28f, 0.24f, roomHeight - 1.0f, 10,
                    0.86f, 0.62f, 0.28f);
    }

    void uploadMesh(unsigned int& vao, unsigned int& vbo, size_t& count,
                    const std::vector<float>& verts) {
        count = verts.size() / 6;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

public:
    explicit PineappleInterior(glm::vec3 center = glm::vec3(28.0f, 0.0f, -18.0f),
                             float radius = 6.4f * 1.35f,
                             float height = 7.4f * 1.35f)
        : houseCenter(center), roomRadius(radius), roomHeight(height),
          roomVAO(0), roomVBO(0), roomVertexCount(0),
          furnitureVAO(0), furnitureVBO(0), furnitureVertexCount(0),
          doorAnimProgress(0.0f), pulseClock(0.0f) {}

    void init() {
        std::vector<float> roomVerts;
        std::vector<float> furnVerts;
        buildRoomGeometry(roomVerts);
        buildFurnitureGeometry(furnVerts);
        uploadMesh(roomVAO, roomVBO, roomVertexCount, roomVerts);
        uploadMesh(furnitureVAO, furnitureVBO, furnitureVertexCount, furnVerts);
    }

    void update(float deltaTime, bool doorOpen) {
        float dt = glm::clamp(deltaTime, 0.0f, 0.05f);
        pulseClock += dt;
        float target = doorOpen ? 1.0f : 0.0f;
        float speed = 2.5f * dt;
        if (doorAnimProgress < target) doorAnimProgress = glm::min(doorAnimProgress + speed, target);
        if (doorAnimProgress > target) doorAnimProgress = glm::max(doorAnimProgress - speed, target);
    }

    bool isInside(const glm::vec3& pos) const {
        float dx = pos.x - houseCenter.x;
        float dz = pos.z - houseCenter.z;
        float distSq = dx * dx + dz * dz;
        float maxR = roomRadius * 0.96f;
        return (distSq <= (maxR * maxR)) && (pos.y >= -1.0f) && (pos.y <= roomHeight + 2.0f);
    }

    void clampInside(glm::vec3& pos) const {
        float dx = pos.x - houseCenter.x;
        float dz = pos.z - houseCenter.z;
        float dist = std::sqrt(dx * dx + dz * dz);
        float maxR = roomRadius - 0.85f;
        if (dist > maxR && dist > 0.0001f) {
            pos.x = houseCenter.x + (dx / dist) * maxR;
            pos.z = houseCenter.z + (dz / dist) * maxR;
        }
        if (pos.y > roomHeight - 0.6f) {
            pos.y = roomHeight - 0.6f;
        }
    }

    void draw(unsigned int program, bool doorOpen, const glm::vec3& cameraPos) const {
        int modelLoc = glGetUniformLocation(program, "model");
        int alphaLoc = glGetUniformLocation(program, "alpha");
        int interiorLoc = glGetUniformLocation(program, "interiorLight");

        glm::mat4 model = glm::translate(glm::mat4(1.0f), houseCenter);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

        bool insideRoom = isInside(cameraPos);
        if (interiorLoc >= 0) {
            glUniform1f(interiorLoc, insideRoom ? 1.0f : 0.0f);
        }

        float roomAlpha = insideRoom ? 1.0f : (doorOpen ? 0.85f : 0.45f);
        if (alphaLoc >= 0) {
            glUniform1f(alphaLoc, roomAlpha);
        }

        GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
        GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
        glDisable(GL_CULL_FACE);

        if (insideRoom) {
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
        }

        glBindVertexArray(roomVAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(roomVertexCount));

        if (alphaLoc >= 0) {
            glUniform1f(alphaLoc, 1.0f);
        }
        glBindVertexArray(furnitureVAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(furnitureVertexCount));

        if (blendWasEnabled) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        if (cullWasEnabled) {
            glEnable(GL_CULL_FACE);
        }
        if (interiorLoc >= 0) {
            glUniform1f(interiorLoc, 0.0f);
        }
        glBindVertexArray(0);
    }

    ~PineappleInterior() {
        glDeleteVertexArrays(1, &roomVAO);
        glDeleteBuffers(1, &roomVBO);
        glDeleteVertexArrays(1, &furnitureVAO);
        glDeleteBuffers(1, &furnitureVBO);
    }
};
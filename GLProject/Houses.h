#pragma once
#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>

// ==========================================================
// شارع المحار (Conch Street)
// بيت بسيط (قبعة/صخرة بتفتح لفوق) + بيت شفيق (x=0) + بيت سبونج بوب (x=+28)
// ==========================================================

class ConchStreetHouses {
private:
    unsigned int VAO, VBO;
    size_t vertexCount;

    unsigned int squidVAO, squidVBO;
    size_t squidVertexCount;

    unsigned int doorVAO[3], doorVBO[3];
    size_t doorVertexCount[3];
    float doorAngle[3] = { 0.0f, 0.0f, 0.0f };
    glm::vec3 doorHinge[3];

    glm::vec3 streetCenter = glm::vec3(0.0f, 0.0f, -18.0f);
    float houseScale = 1.35f;

    void addTri(std::vector<float>& verts, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                float r, float g, float b_col) {
        float v[] = {
            a.x, a.y, a.z, r, g, b_col,
            b.x, b.y, b.z, r, g, b_col,
            c.x, c.y, c.z, r, g, b_col
        };
        verts.insert(verts.end(), std::begin(v), std::end(v));
    }

    void addQuad(std::vector<float>& verts, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4,
                 float r, float g, float b) {
        addTri(verts, p1, p2, p3, r, g, b);
        addTri(verts, p1, p3, p4, r, g, b);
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

    void addCylinder(std::vector<float>& verts, glm::vec3 baseCenter, float rBottom, float rTop,
                     float height, int segs, float r, float g, float b) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 2.0f * 3.14159f / segs;
            float a2 = (i + 1) * 2.0f * 3.14159f / segs;

            glm::vec3 b1(baseCenter.x + cos(a1) * rBottom, baseCenter.y, baseCenter.z + sin(a1) * rBottom);
            glm::vec3 b2(baseCenter.x + cos(a2) * rBottom, baseCenter.y, baseCenter.z + sin(a2) * rBottom);
            glm::vec3 t1(baseCenter.x + cos(a1) * rTop, baseCenter.y + height, baseCenter.z + sin(a1) * rTop);
            glm::vec3 t2(baseCenter.x + cos(a2) * rTop, baseCenter.y + height, baseCenter.z + sin(a2) * rTop);

            float shade = 0.90f + 0.10f * cos(a1);
            addQuad(verts, b1, b2, t2, t1, r * shade, g * shade, b * shade);
            addTri(verts, baseCenter + glm::vec3(0, height, 0), t1, t2, r, g, b);
        }
    }

    void addHemisphere(std::vector<float>& verts, glm::vec3 center, float radius,
                       int stacks, int slices, float r, float g, float b) {
        for (int i = 0; i < stacks; i++) {
            float lat1 = (float)i / stacks * (3.14159f * 0.5f);
            float lat2 = (float)(i + 1) / stacks * (3.14159f * 0.5f);
            for (int j = 0; j < slices; j++) {
                float lon1 = (float)j / slices * (2.0f * 3.14159f);
                float lon2 = (float)(j + 1) / slices * (2.0f * 3.14159f);

                glm::vec3 p1 = center + glm::vec3(cos(lat1) * cos(lon1), sin(lat1), cos(lat1) * sin(lon1)) * radius;
                glm::vec3 p2 = center + glm::vec3(cos(lat1) * cos(lon2), sin(lat1), cos(lat1) * sin(lon2)) * radius;
                glm::vec3 p3 = center + glm::vec3(cos(lat2) * cos(lon2), sin(lat2), cos(lat2) * sin(lon2)) * radius;
                glm::vec3 p4 = center + glm::vec3(cos(lat2) * cos(lon1), sin(lat2), cos(lat2) * sin(lon1)) * radius;

                float shade = 0.85f + 0.15f * sin(lat1);
                addQuad(verts, p1, p2, p3, p4, r * shade, g * shade, b * shade);
            }
        }
    }

    void addFrontCircle(std::vector<float>& verts, glm::vec3 center, float radius,
                        int segs, float r, float g, float b) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 2.0f * 3.14159f / segs;
            float a2 = (i + 1) * 2.0f * 3.14159f / segs;
            addTri(verts, center,
                   center + glm::vec3(cos(a1) * radius, sin(a1) * radius, 0.0f),
                   center + glm::vec3(cos(a2) * radius, sin(a2) * radius, 0.0f),
                   r, g, b);
        }
    }

    void addRingBand(std::vector<float>& verts, float x, float y, float z, float radius,
                     float bandH, int segs, float r, float g, float b) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 2.0f * 3.14159f / segs;
            float a2 = (i + 1) * 2.0f * 3.14159f / segs;
            glm::vec3 b1(x + cos(a1) * radius, y, z + sin(a1) * radius);
            glm::vec3 b2(x + cos(a2) * radius, y, z + sin(a2) * radius);
            glm::vec3 t1(x + cos(a1) * radius, y + bandH, z + sin(a1) * radius);
            glm::vec3 t2(x + cos(a2) * radius, y + bandH, z + sin(a2) * radius);
            addQuad(verts, b1, b2, t2, t1, r, g, b);
        }
    }

    void buildPatrickHouse(std::vector<float>& verts, std::vector<float>& doorVerts, float x, float z) {
        addHemisphere(verts, glm::vec3(x - 6.6f, 0.0f, z + 2.8f), 0.9f, 5, 8, 0.35f, 0.21f, 0.14f);
        addHemisphere(verts, glm::vec3(x + 6.4f, 0.0f, z + 3.0f), 1.1f, 5, 8, 0.38f, 0.23f, 0.15f);
        addHemisphere(verts, glm::vec3(x + 4.8f, 0.0f, z + 5.8f), 0.65f, 4, 8, 0.46f, 0.30f, 0.20f);
        addCylinder(verts, glm::vec3(x, 0.0f, z), 6.8f, 6.8f, 0.18f, 20, 0.18f, 0.14f, 0.12f);

        doorHinge[0] = glm::vec3(x, 0.0f, z - 7.2f);
        glm::vec3 localCenter(0.0f, 0.0f, 7.2f);
        addHemisphere(doorVerts, localCenter, 7.2f, 12, 20, 0.42f, 0.24f, 0.15f);
        addCylinder(doorVerts, localCenter + glm::vec3(0.0f, 6.8f, 0.0f), 0.22f, 0.22f, 3.8f, 10, 0.72f, 0.62f, 0.20f);
        addBox(doorVerts, localCenter + glm::vec3(0.0f, 9.8f, 0.0f), glm::vec3(3.2f, 0.35f, 0.35f), 0.72f, 0.62f, 0.20f);
        addBox(doorVerts, localCenter + glm::vec3(0.0f, 9.8f, 0.0f), glm::vec3(0.35f, 0.35f, 3.2f), 0.72f, 0.62f, 0.20f);
    }

    void buildSquidwardHouse(std::vector<float>& verts, std::vector<float>& doorVerts, float x, float z) {
        float mr = 0.24f, mg = 0.36f, mb = 0.46f;
        addCylinder(verts, glm::vec3(x, 0.0f, z), 6.2f, 5.2f, 17.5f, 16, mr, mg, mb);
        addCylinder(verts, glm::vec3(x, 17.3f, z), 5.3f, 5.0f, 0.55f, 16, mr * 1.12f, mg * 1.12f, mb * 1.12f);

        addBox(verts, glm::vec3(x - 6.0f, 8.8f, z), glm::vec3(1.6f, 6.2f, 2.2f), mr * 0.92f, mg * 0.92f, mb * 0.92f);
        addBox(verts, glm::vec3(x + 6.0f, 8.8f, z), glm::vec3(1.6f, 6.2f, 2.2f), mr * 0.92f, mg * 0.92f, mb * 0.92f);
        addBox(verts, glm::vec3(x, 12.2f, z + 5.1f), glm::vec3(8.5f, 1.5f, 1.8f), mr * 1.08f, mg * 1.08f, mb * 1.08f);
        addBox(verts, glm::vec3(x, 8.5f, z + 6.2f), glm::vec3(2.2f, 7.0f, 2.8f), mr * 1.05f, mg * 1.05f, mb * 1.05f);
        addBox(verts, glm::vec3(x, 5.3f, z + 6.45f), glm::vec3(2.6f, 1.2f, 2.5f), mr * 0.95f, mg * 0.95f, mb * 0.95f);

        addFrontCircle(verts, glm::vec3(x - 2.6f, 10.2f, z + 5.3f), 1.55f, 14, 0.58f, 0.66f, 0.72f);
        addFrontCircle(verts, glm::vec3(x - 2.6f, 10.2f, z + 5.42f), 1.15f, 14, 0.55f, 0.88f, 0.96f);
        addFrontCircle(verts, glm::vec3(x + 2.6f, 10.2f, z + 5.3f), 1.55f, 14, 0.58f, 0.66f, 0.72f);
        addFrontCircle(verts, glm::vec3(x + 2.6f, 10.2f, z + 5.42f), 1.15f, 14, 0.55f, 0.88f, 0.96f);

        addBox(verts, glm::vec3(x - 1.8f, 2.6f, z + 6.0f), glm::vec3(0.45f, 5.4f, 0.9f), mr * 0.82f, mg * 0.82f, mb * 0.82f);
        addBox(verts, glm::vec3(x + 1.8f, 2.6f, z + 6.0f), glm::vec3(0.45f, 5.4f, 0.9f), mr * 0.82f, mg * 0.82f, mb * 0.82f);
        addBox(verts, glm::vec3(x, 5.3f, z + 6.0f), glm::vec3(4.05f, 0.45f, 0.9f), mr * 0.82f, mg * 0.82f, mb * 0.82f);
        // خلفية باب خشبية دافئة بدل الأسود القاتم
        addBox(verts, glm::vec3(x, 2.55f, z + 5.95f), glm::vec3(3.15f, 5.1f, 0.45f), 0.26f, 0.19f, 0.14f);
        addBox(verts, glm::vec3(x, 0.14f, z + 6.75f), glm::vec3(3.8f, 0.28f, 1.1f), 0.36f, 0.42f, 0.46f);

        doorHinge[1] = glm::vec3(x - 1.55f, 0.0f, z + 6.32f);
        addBox(doorVerts, glm::vec3(1.55f, 2.55f, 0.0f), glm::vec3(3.1f, 5.05f, 0.28f), 0.46f, 0.26f, 0.14f);
        addBox(doorVerts, glm::vec3(1.55f, 3.6f, 0.15f), glm::vec3(2.4f, 0.24f, 0.08f), 0.34f, 0.18f, 0.09f);
        addBox(doorVerts, glm::vec3(1.55f, 1.4f, 0.15f), glm::vec3(2.4f, 0.24f, 0.08f), 0.34f, 0.18f, 0.09f);
        addFrontCircle(doorVerts, glm::vec3(2.55f, 2.5f, 0.19f), 0.24f, 10, 0.95f, 0.80f, 0.20f);
    }

    void buildSpongeBobHouse(std::vector<float>& verts, std::vector<float>& doorVerts, float x, float z) {
        addCylinder(verts, glm::vec3(x, 0.0f, z), 6.0f, 6.8f, 7.5f, 18, 0.96f, 0.52f, 0.12f);
        addCylinder(verts, glm::vec3(x, 7.5f, z), 6.8f, 4.6f, 8.0f, 18, 0.98f, 0.58f, 0.14f);

        addRingBand(verts, x, 3.2f, z, 6.38f, 0.26f, 18, 0.82f, 0.40f, 0.08f);
        addRingBand(verts, x, 6.2f, z, 6.72f, 0.26f, 18, 0.82f, 0.40f, 0.08f);
        addRingBand(verts, x, 9.4f, z, 6.30f, 0.26f, 18, 0.84f, 0.44f, 0.09f);
        addRingBand(verts, x, 12.6f, z, 5.45f, 0.26f, 18, 0.84f, 0.44f, 0.09f);

        for (int i = 0; i < 8; i++) {
            float a = i * (2.0f * 3.14159f / 8.0f);
            glm::vec3 base1(x + cos(a - 0.25f) * 3.5f, 15.2f, z + sin(a - 0.25f) * 3.5f);
            glm::vec3 base2(x + cos(a + 0.25f) * 3.5f, 15.2f, z + sin(a + 0.25f) * 3.5f);
            glm::vec3 tip(x + cos(a) * 6.5f, 22.5f, z + sin(a) * 6.5f);
            addTri(verts, base1, base2, tip, 0.18f, 0.72f, 0.24f);
        }
        addTri(verts, glm::vec3(x - 1.8f, 15.2f, z), glm::vec3(x + 1.8f, 15.2f, z), glm::vec3(x, 24.5f, z), 0.22f, 0.80f, 0.28f);

        addBox(verts, glm::vec3(x + 5.7f, 10.6f, z), glm::vec3(1.8f, 0.9f, 0.9f), 0.50f, 0.58f, 0.68f);
        addCylinder(verts, glm::vec3(x + 6.4f, 10.5f, z), 0.75f, 0.75f, 4.5f, 12, 0.55f, 0.62f, 0.72f);
        addCylinder(verts, glm::vec3(x + 6.4f, 14.9f, z), 0.95f, 0.95f, 0.35f, 12, 0.45f, 0.52f, 0.62f);

        addFrontCircle(verts, glm::vec3(x, 2.5f, z + 6.32f), 2.55f, 16, 0.58f, 0.68f, 0.78f);
        addBox(verts, glm::vec3(x, 2.0f, z + 6.36f), glm::vec3(3.9f, 4.0f, 0.35f), 0.28f, 0.18f, 0.10f);
        addBox(verts, glm::vec3(x, 0.14f, z + 7.05f), glm::vec3(4.3f, 0.28f, 1.1f), 0.52f, 0.60f, 0.68f);

        doorHinge[2] = glm::vec3(x - 1.95f, 0.0f, z + 6.58f);
        addBox(doorVerts, glm::vec3(1.95f, 1.85f, 0.0f), glm::vec3(3.9f, 3.65f, 0.26f), 0.44f, 0.54f, 0.66f);
        addFrontCircle(doorVerts, glm::vec3(1.95f, 3.55f, 0.0f), 1.95f, 16, 0.44f, 0.54f, 0.66f);
        addFrontCircle(doorVerts, glm::vec3(2.95f, 2.2f, 0.17f), 0.52f, 12, 0.72f, 0.80f, 0.88f);
        addFrontCircle(doorVerts, glm::vec3(2.95f, 2.2f, 0.20f), 0.28f, 12, 0.44f, 0.54f, 0.66f);

        addFrontCircle(verts, glm::vec3(x - 3.6f, 6.2f, z + 6.45f), 1.50f, 14, 0.58f, 0.68f, 0.78f);
        addFrontCircle(verts, glm::vec3(x - 3.6f, 6.2f, z + 6.56f), 1.05f, 14, 0.62f, 0.90f, 0.98f);

        addFrontCircle(verts, glm::vec3(x + 3.2f, 10.2f, z + 5.95f), 1.50f, 14, 0.58f, 0.68f, 0.78f);
        addFrontCircle(verts, glm::vec3(x + 3.2f, 10.2f, z + 6.06f), 1.05f, 14, 0.62f, 0.90f, 0.98f);
    }

    void uploadMesh(unsigned int& vao, unsigned int& vbo, size_t& count, const std::vector<float>& verts) {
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
    ConchStreetHouses()
        : VAO(0), VBO(0), vertexCount(0),
          squidVAO(0), squidVBO(0), squidVertexCount(0) {
        for (int i = 0; i < 3; i++) {
            doorVAO[i] = 0;
            doorVBO[i] = 0;
            doorVertexCount[i] = 0;
        }
    }

    void setHouseScale(float s) { houseScale = s; }
    float getHouseScale() const { return houseScale; }

    void init() {
        std::vector<float> otherVerts;
        std::vector<float> squidVerts;
        std::vector<float> doorVerts[3];

        buildPatrickHouse(otherVerts, doorVerts[0], -28.0f, -18.0f);
        buildSquidwardHouse(squidVerts, doorVerts[1], 0.0f, -18.0f);
        buildSpongeBobHouse(otherVerts, doorVerts[2], 28.0f, -18.0f);

        uploadMesh(VAO, VBO, vertexCount, otherVerts);
        uploadMesh(squidVAO, squidVBO, squidVertexCount, squidVerts);
        for (int i = 0; i < 3; i++) {
            uploadMesh(doorVAO[i], doorVBO[i], doorVertexCount[i], doorVerts[i]);
        }
    }

    void draw(unsigned int program, const bool doorOpen[3], float deltaTime, bool hideSquidward = false) {
        int modelLoc = glGetUniformLocation(program, "model");
        int alphaLoc = glGetUniformLocation(program, "alpha");
        glm::mat4 identity(1.0f);

        glm::mat4 housesModel = glm::translate(identity, streetCenter);
        housesModel = glm::scale(housesModel, glm::vec3(houseScale));
        housesModel = glm::translate(housesModel, -streetCenter);

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(housesModel));
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));

        if (!hideSquidward) {
            glBindVertexArray(squidVAO);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(squidVertexCount));
        }

        for (int i = 0; i < 3; i++) {
            float target = doorOpen[i] ? (i == 0 ? 75.0f : 90.0f) : 0.0f;
            float speed = 150.0f * deltaTime;
            if (doorAngle[i] < target) doorAngle[i] = glm::min(doorAngle[i] + speed, target);
            if (doorAngle[i] > target) doorAngle[i] = glm::max(doorAngle[i] - speed, target);

            if (hideSquidward && i == 1) continue;

            glm::vec3 scaledHinge = streetCenter + (doorHinge[i] - streetCenter) * houseScale;

            glm::mat4 m(1.0f);
            m = glm::translate(m, scaledHinge);
            if (i == 0) {
                m = glm::rotate(m, glm::radians(-doorAngle[i]), glm::vec3(1.0f, 0.0f, 0.0f));
            } else {
                m = glm::rotate(m, glm::radians(-doorAngle[i]), glm::vec3(0.0f, 1.0f, 0.0f));
            }
            m = glm::scale(m, glm::vec3(houseScale));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(m));

            if (alphaLoc >= 0) {
                float dAlpha = (i == 2 && doorOpen[2] && doorAngle[2] > 45.0f) ? 0.55f : 1.0f;
                glUniform1f(alphaLoc, dAlpha);
            }

            glBindVertexArray(doorVAO[i]);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(doorVertexCount[i]));
        }

        if (alphaLoc >= 0) glUniform1f(alphaLoc, 1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
        glBindVertexArray(0);
    }

    ~ConchStreetHouses() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteVertexArrays(1, &squidVAO);
        glDeleteBuffers(1, &squidVBO);
        for (int i = 0; i < 3; i++) {
            glDeleteVertexArrays(1, &doorVAO[i]);
            glDeleteBuffers(1, &doorVBO[i]);
        }
    }
};
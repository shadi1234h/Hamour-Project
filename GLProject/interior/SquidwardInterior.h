#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>
#include <algorithm>
#include "libs/glad_loader_docs.h"

class SquidwardInterior {
private:
    glm::vec3 center;
    float radius;
    float height;

    GLuint vao = 0, vbo = 0;
    GLsizei vertexCount = 0;

    void pushTri(std::vector<float>& verts,
                 glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 col) {
        auto pushV = [&](glm::vec3 p) {
            verts.push_back(p.x); verts.push_back(p.y); verts.push_back(p.z);
            verts.push_back(col.r); verts.push_back(col.g); verts.push_back(col.b);
        };
        pushV(a); pushV(b); pushV(c);
    }

    void pushQuadCCW(std::vector<float>& verts,
                     glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
                     glm::vec3 col) {
        pushTri(verts, a, b, c, col);
        pushTri(verts, a, c, d, col);
    }

    void pushBox(std::vector<float>& verts, glm::vec3 pos, glm::vec3 size, glm::vec3 col) {
        glm::vec3 h = size * 0.5f;
        glm::vec3 p000 = pos + glm::vec3(-h.x, -h.y, -h.z);
        glm::vec3 p100 = pos + glm::vec3( h.x, -h.y, -h.z);
        glm::vec3 p110 = pos + glm::vec3( h.x,  h.y, -h.z);
        glm::vec3 p010 = pos + glm::vec3(-h.x,  h.y, -h.z);
        glm::vec3 p001 = pos + glm::vec3(-h.x, -h.y,  h.z);
        glm::vec3 p101 = pos + glm::vec3( h.x, -h.y,  h.z);
        glm::vec3 p111 = pos + glm::vec3( h.x,  h.y,  h.z);
        glm::vec3 p011 = pos + glm::vec3(-h.x,  h.y,  h.z);

        pushQuadCCW(verts, p001, p101, p111, p011, col);
        pushQuadCCW(verts, p100, p000, p010, p110, col);
        pushQuadCCW(verts, p000, p001, p011, p010, col);
        pushQuadCCW(verts, p101, p100, p110, p111, col);
        pushQuadCCW(verts, p011, p111, p110, p010, col);
        pushQuadCCW(verts, p000, p100, p101, p001, col);
    }

public:
    SquidwardInterior(glm::vec3 c, float r, float h)
        : center(c), radius(r), height(h) {}

    void init() {
        std::vector<float> verts;

        // لوحة ألوان متناسقة مع شخصية شفيق (أزرق هادئ + خشب + لمسات دافئة)
        glm::vec3 floorBase(0.30f, 0.41f, 0.47f);
        glm::vec3 floorTile(0.36f, 0.48f, 0.54f);
        glm::vec3 wallCol  (0.45f, 0.60f, 0.67f);
        glm::vec3 trimCol  (0.26f, 0.36f, 0.43f);
        glm::vec3 rugCol   (0.18f, 0.34f, 0.58f);
        glm::vec3 rugBorder(0.78f, 0.68f, 0.42f);
        glm::vec3 woodCol  (0.55f, 0.36f, 0.22f);
        glm::vec3 darkWood (0.35f, 0.22f, 0.14f);
        glm::vec3 canvasCol(0.92f, 0.89f, 0.82f);
        glm::vec3 artAccent(0.85f, 0.48f, 0.28f);
        glm::vec3 lampGlow (1.00f, 0.92f, 0.68f);
        glm::vec3 windowSky(0.58f, 0.86f, 0.95f);

        float w = radius * 0.92f;
        float d = radius * 0.92f;
        float h = height * 0.78f;
        float t = 0.35f;

        // أرضية مقسّمة لمربعات خفيفة حتى تعطي عمق واضح
        int grid = 4;
        float cellW = (w * 2.0f) / grid;
        float cellD = (d * 2.0f) / grid;
        for (int gx = 0; gx < grid; ++gx) {
            for (int gz = 0; gz < grid; ++gz) {
                float x0 = -w + gx * cellW;
                float z0 = -d + gz * cellD;
                glm::vec3 c = ((gx + gz) % 2 == 0) ? floorBase : floorTile;
                pushQuadCCW(verts,
                            glm::vec3(x0, 0.04f, z0 + cellD),
                            glm::vec3(x0 + cellW, 0.04f, z0 + cellD),
                            glm::vec3(x0 + cellW, 0.04f, z0),
                            glm::vec3(x0, 0.04f, z0),
                            c);
            }
        }

        // سقف مغلق بالكامل لمنع أي تسريب رؤية من الأعلى
        pushBox(verts, glm::vec3(0.0f, h, 0.0f), glm::vec3(w * 2.0f + t, t, d * 2.0f + t), trimCol);

        // الجدران الأربعة (الخلفي + الجانبيان + الأمامي مع فتحة باب)
        pushBox(verts, glm::vec3(0.0f, h * 0.5f, -d), glm::vec3(w * 2.0f + t, h, t), wallCol);
        pushBox(verts, glm::vec3(-w,   h * 0.5f, 0.0f), glm::vec3(t, h, d * 2.0f + t), wallCol);
        pushBox(verts, glm::vec3( w,   h * 0.5f, 0.0f), glm::vec3(t, h, d * 2.0f + t), wallCol);

        float doorW = 3.2f;
        float sideW = std::max(0.6f, (w * 2.0f - doorW) * 0.5f);
        pushBox(verts, glm::vec3(-doorW * 0.5f - sideW * 0.5f, h * 0.5f, d), glm::vec3(sideW, h, t), wallCol);
        pushBox(verts, glm::vec3( doorW * 0.5f + sideW * 0.5f, h * 0.5f, d), glm::vec3(sideW, h, t), wallCol);
        // عتبة علوية فوق الباب لإغلاق الفراغ تماماً
        pushBox(verts, glm::vec3(0.0f, h - 0.9f, d), glm::vec3(doorW + 0.2f, 1.8f, t), trimCol);

        // وزرة سفلية حول الجدران
        pushBox(verts, glm::vec3(0.0f, 0.25f, -d + 0.22f), glm::vec3(w * 1.95f, 0.5f, 0.14f), trimCol);
        pushBox(verts, glm::vec3(-w + 0.22f, 0.25f, 0.0f), glm::vec3(0.14f, 0.5f, d * 1.95f), trimCol);
        pushBox(verts, glm::vec3( w - 0.22f, 0.25f, 0.0f), glm::vec3(0.14f, 0.5f, d * 1.95f), trimCol);

        // سجادة بإطار
        pushBox(verts, glm::vec3(0.0f, 0.08f, 0.2f), glm::vec3(w * 1.05f, 0.08f, d * 0.85f), rugBorder);
        pushBox(verts, glm::vec3(0.0f, 0.11f, 0.2f), glm::vec3(w * 0.92f, 0.08f, d * 0.72f), rugCol);

        // مكتب + كرسي + مصباح
        glm::vec3 deskPos(-w * 0.45f, 0.0f, -d * 0.35f);
        pushBox(verts, deskPos + glm::vec3(0.0f, 1.45f, 0.0f), glm::vec3(3.4f, 0.25f, 1.7f), woodCol);
        pushBox(verts, deskPos + glm::vec3(-1.4f, 0.72f, -0.6f), glm::vec3(0.25f, 1.45f, 0.25f), darkWood);
        pushBox(verts, deskPos + glm::vec3( 1.4f, 0.72f, -0.6f), glm::vec3(0.25f, 1.45f, 0.25f), darkWood);
        pushBox(verts, deskPos + glm::vec3(-1.4f, 0.72f,  0.6f), glm::vec3(0.25f, 1.45f, 0.25f), darkWood);
        pushBox(verts, deskPos + glm::vec3( 1.4f, 0.72f,  0.6f), glm::vec3(0.25f, 1.45f, 0.25f), darkWood);
        pushBox(verts, deskPos + glm::vec3(0.0f, 1.85f, 0.0f), glm::vec3(0.85f, 0.55f, 0.85f), lampGlow);

        // كرسي أمام المكتب
        pushBox(verts, deskPos + glm::vec3(0.0f, 0.85f, 1.55f), glm::vec3(1.2f, 0.2f, 1.2f), darkWood);
        pushBox(verts, deskPos + glm::vec3(0.0f, 1.65f, 2.05f), glm::vec3(1.2f, 1.4f, 0.2f), woodCol);

        // حامل لوحة فنية + لوحة على الجدار الخلفي
        glm::vec3 easelPos(w * 0.42f, 0.0f, -d * 0.42f);
        pushBox(verts, easelPos + glm::vec3(0.0f, 2.4f, 0.0f), glm::vec3(2.2f, 2.8f, 0.18f), canvasCol);
        pushBox(verts, easelPos + glm::vec3(0.0f, 2.4f, 0.11f), glm::vec3(1.2f, 1.2f, 0.06f), artAccent);
        pushBox(verts, easelPos + glm::vec3(-1.15f, 1.8f, -0.1f), glm::vec3(0.18f, 3.6f, 0.18f), darkWood);
        pushBox(verts, easelPos + glm::vec3( 1.15f, 1.8f, -0.1f), glm::vec3(0.18f, 3.6f, 0.18f), darkWood);

        // نافذة مضيئة على الجدار الخلفي
        pushBox(verts, glm::vec3(0.0f, h * 0.55f, -d + 0.28f), glm::vec3(3.6f, 2.4f, 0.14f), windowSky);

        // ثريا/مصباح سقف
        pushBox(verts, glm::vec3(0.0f, h - 0.55f, 0.0f), glm::vec3(1.8f, 0.35f, 1.8f), lampGlow);

        vertexCount = static_cast<GLsizei>(verts.size() / 6);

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

    bool isInside(const glm::vec3& pos) const {
        glm::vec3 local = pos - center;
        float halfW = radius * 0.85f;
        float halfD = radius * 0.85f;
        return (std::abs(local.x) < halfW &&
                std::abs(local.z) < halfD &&
                local.y >= 0.0f &&
                local.y <= height * 0.78f);
    }

    void draw(GLuint program) {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), center);
        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(m));
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);
    }

    ~SquidwardInterior() {
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
    }
};
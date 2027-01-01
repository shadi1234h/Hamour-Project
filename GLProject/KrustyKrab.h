#pragma once
#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>

// ==========================================================
// مطعم مستر سلطع - الهيكل الخشبي الخارجي والامتداد الداخلي فقط
// مفرّغ من عند الباب والنوافذ (بدون أبواب وبدون زجاج)
// ==========================================================

class KrustyKrabWoodShell {
private:
    unsigned int woodVAO = 0, woodVBO = 0;
    size_t woodVertexCount = 0;

    glm::vec3 centerPos;
    float baseY = 0.0f;

    // قصة 0: دوال أساسية لبناء المثلثات والرباعيات والصناديق والأقواس
    void addTri(std::vector<float>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                float r, float g, float bCol) {
        float data[] = {
            a.x, a.y, a.z, r, g, bCol,
            b.x, b.y, b.z, r, g, bCol,
            c.x, c.y, c.z, r, g, bCol
        };
        v.insert(v.end(), std::begin(data), std::end(data));
    }

    void addQuad(std::vector<float>& v, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4,
                 float r, float g, float bCol) {
        addTri(v, p1, p2, p3, r, g, bCol);
        addTri(v, p1, p3, p4, r, g, bCol);
    }

    void addWoodBox(std::vector<float>& v, glm::vec3 center, glm::vec3 size,
                    float r, float g, float bCol) {
        float hx = size.x * 0.5f, hy = size.y * 0.5f, hz = size.z * 0.5f;
        glm::vec3 p000 = center + glm::vec3(-hx, -hy,  hz);
        glm::vec3 p100 = center + glm::vec3( hx, -hy,  hz);
        glm::vec3 p110 = center + glm::vec3( hx,  hy,  hz);
        glm::vec3 p010 = center + glm::vec3(-hx,  hy,  hz);
        glm::vec3 p001 = center + glm::vec3(-hx, -hy, -hz);
        glm::vec3 p101 = center + glm::vec3( hx, -hy, -hz);
        glm::vec3 p111 = center + glm::vec3( hx,  hy, -hz);
        glm::vec3 p011 = center + glm::vec3(-hx,  hy, -hz);

        addQuad(v, p000, p100, p110, p010, r, g, bCol);
        addQuad(v, p101, p001, p011, p111, r * 0.82f, g * 0.82f, bCol * 0.82f);
        addQuad(v, p001, p000, p010, p011, r * 0.90f, g * 0.90f, bCol * 0.90f);
        addQuad(v, p100, p101, p111, p110, r * 0.90f, g * 0.90f, bCol * 0.90f);
        addQuad(v, p010, p110, p111, p011, r * 1.06f, g * 1.06f, bCol * 1.06f);
        addQuad(v, p001, p101, p100, p000, r * 0.74f, g * 0.74f, bCol * 0.74f);
    }

    // قصة 1: الأرضية الخشبية الكبيرة وامتدادها الداخلي والخارجي
    void buildWoodFloorAndExtension(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY;

        // منصة خشبية ضخمة أسفل كامل المبنى
        addWoodBox(v, glm::vec3(x, y + 0.4f, z), glm::vec3(36.0f, 0.8f, 28.0f), 0.42f, 0.27f, 0.15f);

        // امتداد أرضية خشبية داخلية متصلة (ألواح عريضة)
        addWoodBox(v, glm::vec3(x, y + 0.86f, z), glm::vec3(32.0f, 0.16f, 24.0f), 0.54f, 0.36f, 0.21f);

        // امتداد ممر/رصيف خشبي أمامي نحو الخارج (-Z)
        addWoodBox(v, glm::vec3(x, y + 0.35f, z - 17.5f), glm::vec3(11.0f, 0.7f, 8.0f), 0.38f, 0.25f, 0.14f);
    }

    // قصة 2: الجدران الخشبية المفرّغة (فتحة باب أمامية + فتحات نوافذ جانبية)
    void buildHollowWoodWalls(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 0.94f;
        float wallH = 9.5f;
        float wallT = 0.9f;
        float halfW = 15.0f;
        float halfD = 11.2f;
        float midY = y + wallH * 0.5f;

        // الجدار الخلفي (+Z) خشبي كامل
        addWoodBox(v, glm::vec3(x, midY, z + halfD), glm::vec3(halfW * 2.0f, wallH, wallT), 0.48f, 0.31f, 0.18f);

        // الواجهة الأمامية (-Z): مفرّغة في الوسط لفتحة باب بعرض 5.6 وارتفاع 6.2
        float doorW = 5.6f;
        float doorH = 6.2f;
        float sideW = (halfW * 2.0f - doorW) * 0.5f;

        addWoodBox(v, glm::vec3(x - doorW * 0.5f - sideW * 0.5f, midY, z - halfD),
                   glm::vec3(sideW, wallH, wallT), 0.50f, 0.33f, 0.19f);
        addWoodBox(v, glm::vec3(x + doorW * 0.5f + sideW * 0.5f, midY, z - halfD),
                   glm::vec3(sideW, wallH, wallT), 0.50f, 0.33f, 0.19f);
        // عتبة خشبية فوق فتحة الباب
        addWoodBox(v, glm::vec3(x, y + doorH + (wallH - doorH) * 0.5f, z - halfD),
                   glm::vec3(doorW, wallH - doorH, wallT), 0.46f, 0.30f, 0.17f);

        // الجداران الجانبيان (-X و +X): مقسّمان لترك نافذتين مفرّغتين في كل جانب
        float sillH = 2.6f;
        float winH = 4.2f;
        float headH = wallH - sillH - winH;

        // شريط سفلي وعلوي مستمر على الجانبين
        addWoodBox(v, glm::vec3(x - halfW, y + sillH * 0.5f, z),
                   glm::vec3(wallT, sillH, halfD * 2.0f), 0.47f, 0.30f, 0.17f);
        addWoodBox(v, glm::vec3(x + halfW, y + sillH * 0.5f, z),
                   glm::vec3(wallT, sillH, halfD * 2.0f), 0.47f, 0.30f, 0.17f);

        addWoodBox(v, glm::vec3(x - halfW, y + sillH + winH + headH * 0.5f, z),
                   glm::vec3(wallT, headH, halfD * 2.0f), 0.47f, 0.30f, 0.17f);
        addWoodBox(v, glm::vec3(x + halfW, y + sillH + winH + headH * 0.5f, z),
                   glm::vec3(wallT, headH, halfD * 2.0f), 0.47f, 0.30f, 0.17f);

        // فواصل خشبية بين فتحات النوافذ (3 أعمدة فاصلة على كل جانب)
        float zPosts[3] = { z - 7.8f, z, z + 7.8f };
        for (float pz : zPosts) {
            addWoodBox(v, glm::vec3(x - halfW, y + sillH + winH * 0.5f, pz),
                       glm::vec3(wallT + 0.15f, winH, 2.2f), 0.43f, 0.28f, 0.16f);
            addWoodBox(v, glm::vec3(x + halfW, y + sillH + winH * 0.5f, pz),
                       glm::vec3(wallT + 0.15f, winH, 2.2f), 0.43f, 0.28f, 0.16f);
        }
    }

    // قصة 3: أعمدة خشبية ضخمة على الأطراف لتعزيز الكتلة
    void buildCornerAndSidePillars(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 0.94f;
        float h = 10.2f;

        float xs[3] = { x - 15.6f, x, x + 15.6f };
        float zs[2] = { z - 11.6f, z + 11.6f };
        for (float px : xs) {
            for (float pz : zs) {
                addWoodBox(v, glm::vec3(px, y + h * 0.5f, pz),
                           glm::vec3(1.8f, h, 1.8f), 0.36f, 0.23f, 0.13f);
            }
        }
    }

    // قصة 4: سقف مصيدة السرطان الخشبي المنحني (أقواس متتابعة على طول المبنى)
    void buildCurvedTrapRoof(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 10.44f;

        // حافة سقف خشبية عريضة
        addWoodBox(v, glm::vec3(x, y + 0.45f, z), glm::vec3(34.2f, 0.9f, 25.0f), 0.35f, 0.22f, 0.13f);

        // أقواس خشبية منحنية عبر عرض المبنى (تشكّل الانحناءة العلوية)
        const int arcSegs = 12;
        float spanX = 15.5f;
        float archH = 6.2f;
        float ribZs[5] = { z - 10.5f, z - 5.25f, z, z + 5.25f, z + 10.5f };

        for (float rz : ribZs) {
            for (int i = 0; i < arcSegs; i++) {
                float t0 = -1.0f + 2.0f * i / arcSegs;
                float t1 = -1.0f + 2.0f * (i + 1) / arcSegs;

                float x0 = x + t0 * spanX;
                float x1 = x + t1 * spanX;
                float y0 = y + 0.9f + std::cos(t0 * 1.570796f) * archH;
                float y1 = y + 0.9f + std::cos(t1 * 1.570796f) * archH;

                glm::vec3 mid((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, rz);
                float segLen = std::hypot(x1 - x0, y1 - y0) + 0.35f;
                float angle = std::atan2(y1 - y0, x1 - x0);

                glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 0.0f, 1.0f));
                glm::vec3 halfS(segLen * 0.5f, 0.45f, 0.85f);

                // بناء لوح مائل بسيط عبر تحويل 8 زوايا محلية
                glm::vec3 localPts[8] = {
                    {-halfS.x, -halfS.y,  halfS.z}, { halfS.x, -halfS.y,  halfS.z},
                    { halfS.x,  halfS.y,  halfS.z}, {-halfS.x,  halfS.y,  halfS.z},
                    {-halfS.x, -halfS.y, -halfS.z}, { halfS.x, -halfS.y, -halfS.z},
                    { halfS.x,  halfS.y, -halfS.z}, {-halfS.x,  halfS.y, -halfS.z}
                };
                glm::vec3 p[8];
                for (int k = 0; k < 8; k++) p[k] = mid + glm::vec3(rot * glm::vec4(localPts[k], 1.0f));

                addQuad(v, p[0], p[1], p[2], p[3], 0.46f, 0.30f, 0.17f);
                addQuad(v, p[5], p[4], p[7], p[6], 0.38f, 0.24f, 0.14f);
                addQuad(v, p[4], p[0], p[3], p[7], 0.41f, 0.27f, 0.15f);
                addQuad(v, p[1], p[5], p[6], p[2], 0.41f, 0.27f, 0.15f);
                addQuad(v, p[3], p[2], p[6], p[7], 0.50f, 0.33f, 0.19f);
            }
        }

        // عارضة قمة خشبية تصل الأقواس من الأمام للخلف
        addWoodBox(v, glm::vec3(x, y + 0.9f + archH + 0.25f, z),
                   glm::vec3(2.2f, 0.7f, 23.5f), 0.33f, 0.21f, 0.12f);
    }

public:
    explicit KrustyKrabWoodShell(glm::vec3 center = glm::vec3(0.0f, 0.0f, 44.0f))
        : centerPos(center) {}

    void init(float groundY) {
        baseY = groundY;
        std::vector<float> verts;

        buildWoodFloorAndExtension(verts);
        buildHollowWoodWalls(verts);
        buildCornerAndSidePillars(verts);
        buildCurvedTrapRoof(verts);

        woodVertexCount = verts.size() / 6;
        glGenVertexArrays(1, &woodVAO);
        glGenBuffers(1, &woodVBO);
        glBindVertexArray(woodVAO);
        glBindBuffer(GL_ARRAY_BUFFER, woodVBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);
    }

    void draw(unsigned int program) const {
        int modelLoc = glGetUniformLocation(program, "model");
        int alphaLoc = glGetUniformLocation(program, "alpha");

        glm::mat4 identity(1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
        if (alphaLoc >= 0) glUniform1f(alphaLoc, 1.0f);

        glBindVertexArray(woodVAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(woodVertexCount));
        glBindVertexArray(0);
    }

    ~KrustyKrabWoodShell() {
        glDeleteVertexArrays(1, &woodVAO);
        glDeleteBuffers(1, &woodVBO);
    }
};

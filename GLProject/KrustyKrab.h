#pragma once // منع تضمين الملف أكثر من مرة أثناء الترجمة
#include "libs/glad_loader_docs.h" // تحميل دوال OpenGL الحديثة عبر GLAD
#include <glm/glm.hpp> // المتجهات والمصفوفات (vec3, mat4)
#include <glm/gtc/matrix_transform.hpp> // دوال التحويل: translate و rotate
#include <glm/gtc/type_ptr.hpp> // تحويل المصفوفات إلى float* لإرسالها للـ uniforms
#include <vector> // مصفوفات ديناميكية لتجميع رؤوس المثلثات
#include <cmath> // دوال sin, cos, hypot, fabs, sqrt
#include <algorithm> // دوال std::min, std::max, std::clamp
#include <iterator> // دوال std::begin و std::end

// ============================================================================
// كلاس KrustyKrabWoodShell
// يبني مطعم مستر سلطع (Krusty Krab) بأسلوب طبقي متوافق مع envProgram:
// - فتحة باب أمامية موسّعة (7.2x6.4) مع بابين مزدوجين وبدون عمود في الوسط.
// - أرضية خشبية فاتحة، جدران مفرّغة، أعمدة زوايا/أطراف، وسقف منحني.
// - زجاج شفاف على النوافذ وفي الفراغات العلوية تحت قوس السقف.
// - 4 طاولات خشبية + كاشير قارب شفيق الفضي/الأبيض + مشواة واحدة + طاولة تحضير.
// - تصادم جدران حقيقي + تصادم كامل لجميع الأثاث الداخلي.
// ============================================================================
class KrustyKrabWoodShell {
private:
    // مخازن الأجسام الخشبية والداخلية المعتمة (تُرفع مرة واحدة في init)
    unsigned int woodVAO = 0, woodVBO = 0; // VAO للتنسيق، VBO لتخزين الرؤوس
    size_t woodVertexCount = 0; // عدد الرؤوس (كل رأس = 6 floats: pos + color)

    // مخزن الزجاج الشفاف (مفصول ليُرسَم بعد المعتمات مع alpha < 1)
    unsigned int glassVAO = 0, glassVBO = 0;
    size_t glassVertexCount = 0;

    // مخازن البابين المزدوجين (0 = يسار، 1 = يمين)
    unsigned int doorVAO[2] = { 0, 0 }, doorVBO[2] = { 0, 0 };
    size_t doorVertexCount[2] = { 0, 0 };
    glm::vec3 doorHinge[2]; // نقطة المفصل العالمية لكل ضلفة
    float doorAngle[2] = { 0.0f, 0.0f }; // الزاوية الحالية بالدرجات (0 = مغلق، 85 = مفتوح)

    // إحداثيات المطعم المرجعية
    glm::vec3 centerPos; // مركز المطعم (x, y, z)
    float baseY = 0.0f; // ارتفاع الأرضية المأخوذ من env.getHeight(x, z)

    // ثوابت هندسية موحّدة للفتحات والتصادم
    static constexpr float HALF_W = 15.0f; // نصف عرض الجدران (العرض الكلي = 30)
    static constexpr float HALF_D = 11.2f; // نصف عمق الجدران (العمق الكلي = 22.4)
    static constexpr float DOOR_HALF_W = 3.6f; // نصف عرض فتحة الباب الموسّعة (العرض الكلي = 7.2)

    // ------------------------------------------------------------------------
    // دوال الهندسة والتصادم المساعدة
    // ------------------------------------------------------------------------
    static glm::vec3 pushOutBox(glm::vec3 pos, float minX, float maxX, float minZ, float maxZ, float radius) {
        float exMinX = minX - radius;
        float exMaxX = maxX + radius;
        float exMinZ = minZ - radius;
        float exMaxZ = maxZ + radius;

        if (pos.x > exMinX && pos.x < exMaxX && pos.z > exMinZ && pos.z < exMaxZ) {
            float dLeft  = pos.x - exMinX;
            float dRight = exMaxX - pos.x;
            float dFront = pos.z - exMinZ;
            float dBack  = exMaxZ - pos.z;

            float minPen = std::min(std::min(dLeft, dRight), std::min(dFront, dBack));
            if (minPen == dLeft)       pos.x = exMinX;
            else if (minPen == dRight) pos.x = exMaxX;
            else if (minPen == dFront) pos.z = exMinZ;
            else                       pos.z = exMaxZ;
        }
        return pos;
    }

    static glm::vec3 pushOutCircle(glm::vec3 pos, float cx, float cz, float objRadius, float playerRadius) {
        float dx = pos.x - cx;
        float dz = pos.z - cz;
        float distSq = dx * dx + dz * dz;
        float minDist = objRadius + playerRadius;

        if (distSq < minDist * minDist) {
            float dist = std::sqrt(distSq);
            if (dist < 0.0001f) {
                pos.x = cx + minDist;
            } else {
                float push = minDist / dist;
                pos.x = cx + dx * push;
                pos.z = cz + dz * push;
            }
        }
        return pos;
    }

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
        addQuad(v, p101, p001, p011, p111, r * 0.84f, g * 0.84f, bCol * 0.84f);
        addQuad(v, p001, p000, p010, p011, r * 0.91f, g * 0.91f, bCol * 0.91f);
        addQuad(v, p100, p101, p111, p110, r * 0.91f, g * 0.91f, bCol * 0.91f);
        addQuad(v, p010, p110, p111, p011, r * 1.06f, g * 1.06f, bCol * 1.06f);
        addQuad(v, p001, p101, p100, p000, r * 0.76f, g * 0.76f, bCol * 0.76f);
    }

    void addWoodCylinder(std::vector<float>& v, glm::vec3 baseCenter, float rBottom, float rTop,
                         float height, int segs, float r, float g, float bCol) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 6.283185f / segs;
            float a2 = (i + 1) * 6.283185f / segs;

            glm::vec3 b1(baseCenter.x + std::cos(a1) * rBottom, baseCenter.y, baseCenter.z + std::sin(a1) * rBottom);
            glm::vec3 b2(baseCenter.x + std::cos(a2) * rBottom, baseCenter.y, baseCenter.z + std::sin(a2) * rBottom);
            glm::vec3 t1(baseCenter.x + std::cos(a1) * rTop, baseCenter.y + height, baseCenter.z + std::sin(a1) * rTop);
            glm::vec3 t2(baseCenter.x + std::cos(a2) * rTop, baseCenter.y + height, baseCenter.z + std::sin(a2) * rTop);

            float shade = 0.88f + 0.12f * std::cos(a1);
            addQuad(v, b1, b2, t2, t1, r * shade, g * shade, bCol * shade);
        }
    }

    // ------------------------------------------------------------------------
    // قصة 1: الأرضية الخشبية الفاتحة وامتدادها الداخلي والأمامي
    // ------------------------------------------------------------------------
    void buildWoodFloorAndExtension(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY;
        addWoodBox(v, glm::vec3(x, y + 0.4f, z), glm::vec3(36.0f, 0.8f, 28.0f), 0.56f, 0.39f, 0.24f);
        addWoodBox(v, glm::vec3(x, y + 0.86f, z), glm::vec3(32.0f, 0.16f, 24.0f), 0.72f, 0.54f, 0.34f);
        addWoodBox(v, glm::vec3(x, y + 0.35f, z - 17.5f), glm::vec3(12.0f, 0.7f, 8.0f), 0.52f, 0.36f, 0.22f);
    }

    // ------------------------------------------------------------------------
    // قصة 2: الجدران الخشبية المفرّغة (فتحة باب 7.2x6.4 + نوافذ جانبية)
    // ------------------------------------------------------------------------
    void buildHollowWoodWalls(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 0.94f;
        float wallH = 9.5f;
        float wallT = 0.9f;
        float midY = y + wallH * 0.5f;

        // الجدار الخلفي مصمت
        addWoodBox(v, glm::vec3(x, midY, z + HALF_D), glm::vec3(HALF_W * 2.0f, wallH, wallT), 0.48f, 0.31f, 0.18f);

        // الواجهة الأمامية مقسّمة لترك فتحة الباب (7.2 x 6.4)
        float doorW = DOOR_HALF_W * 2.0f;
        float doorH = 6.4f;
        float sideW = (HALF_W * 2.0f - doorW) * 0.5f;

        addWoodBox(v, glm::vec3(x - DOOR_HALF_W - sideW * 0.5f, midY, z - HALF_D),
                   glm::vec3(sideW, wallH, wallT), 0.50f, 0.33f, 0.19f);
        addWoodBox(v, glm::vec3(x + DOOR_HALF_W + sideW * 0.5f, midY, z - HALF_D),
                   glm::vec3(sideW, wallH, wallT), 0.50f, 0.33f, 0.19f);
        addWoodBox(v, glm::vec3(x, y + doorH + (wallH - doorH) * 0.5f, z - HALF_D),
                   glm::vec3(doorW, wallH - doorH, wallT), 0.46f, 0.30f, 0.17f);

        // الجداران الجانبيان مع فتحات نوافذ مفرّغة
        float sillH = 2.6f, winH = 4.2f, headH = wallH - sillH - winH;
        addWoodBox(v, glm::vec3(x - HALF_W, y + sillH * 0.5f, z), glm::vec3(wallT, sillH, HALF_D * 2.0f), 0.47f, 0.30f, 0.17f);
        addWoodBox(v, glm::vec3(x + HALF_W, y + sillH * 0.5f, z), glm::vec3(wallT, sillH, HALF_D * 2.0f), 0.47f, 0.30f, 0.17f);
        addWoodBox(v, glm::vec3(x - HALF_W, y + sillH + winH + headH * 0.5f, z), glm::vec3(wallT, headH, HALF_D * 2.0f), 0.47f, 0.30f, 0.17f);
        addWoodBox(v, glm::vec3(x + HALF_W, y + sillH + winH + headH * 0.5f, z), glm::vec3(wallT, headH, HALF_D * 2.0f), 0.47f, 0.30f, 0.17f);

        float zPosts[3] = { z - 7.8f, z, z + 7.8f };
        for (float pz : zPosts) {
            addWoodBox(v, glm::vec3(x - HALF_W, y + sillH + winH * 0.5f, pz), glm::vec3(wallT + 0.15f, winH, 2.2f), 0.43f, 0.28f, 0.16f);
            addWoodBox(v, glm::vec3(x + HALF_W, y + sillH + winH * 0.5f, pz), glm::vec3(wallT + 0.15f, winH, 2.2f), 0.43f, 0.28f, 0.16f);
        }
    }

    // ------------------------------------------------------------------------
    // قصة 3: أعمدة الزوايا والأطراف فقط (بدون عمود في منتصف الباب الأمامي)
    // ------------------------------------------------------------------------
    void buildCornerAndSidePillars(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 0.94f;
        float h = 10.2f;

        float frontBackXs[3] = { x - 15.6f, x, x + 15.6f };
        float backZ = z + 11.6f;
        for (float px : frontBackXs) {
            addWoodBox(v, glm::vec3(px, y + h * 0.5f, backZ), glm::vec3(1.8f, h, 1.8f), 0.36f, 0.23f, 0.13f);
        }

        float frontXs[2] = { x - 15.6f, x + 15.6f };
        float frontZ = z - 11.6f;
        for (float px : frontXs) {
            addWoodBox(v, glm::vec3(px, y + h * 0.5f, frontZ), glm::vec3(1.8f, h, 1.8f), 0.36f, 0.23f, 0.13f);
        }
    }

    // ------------------------------------------------------------------------
    // قصة 4: سقف مصيدة السرطان الخشبي المنحني
    // ------------------------------------------------------------------------
    void buildCurvedTrapRoof(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 10.44f;
        addWoodBox(v, glm::vec3(x, y + 0.45f, z), glm::vec3(34.2f, 0.9f, 25.0f), 0.35f, 0.22f, 0.13f);

        const int arcSegs = 12;
        float spanX = 15.5f, archH = 6.2f;
        float ribZs[5] = { z - 10.5f, z - 5.25f, z, z + 5.25f, z + 10.5f };

        for (float rz : ribZs) {
            for (int i = 0; i < arcSegs; i++) {
                float t0 = -1.0f + 2.0f * i / arcSegs;
                float t1 = -1.0f + 2.0f * (i + 1) / arcSegs;

                float x0 = x + t0 * spanX, x1 = x + t1 * spanX;
                float y0 = y + 0.9f + std::cos(t0 * 1.570796f) * archH;
                float y1 = y + 0.9f + std::cos(t1 * 1.570796f) * archH;

                glm::vec3 mid((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, rz);
                float segLen = std::hypot(x1 - x0, y1 - y0) + 0.35f;
                float angle = std::atan2(y1 - y0, x1 - x0);

                glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 0.0f, 1.0f));
                glm::vec3 halfS(segLen * 0.5f, 0.45f, 0.85f);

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

        addWoodBox(v, glm::vec3(x, y + 0.9f + archH + 0.25f, z), glm::vec3(2.2f, 0.7f, 23.5f), 0.33f, 0.21f, 0.12f);
    }

    // ------------------------------------------------------------------------
    // قصة 5: إطارات النوافذ والباب + الزجاج الشفاف (الجانبي والعلوي)
    // ------------------------------------------------------------------------
    void buildFramesAndGlass(std::vector<float>& woodVerts, std::vector<float>& glassVerts) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 0.94f;
        float doorW = DOOR_HALF_W * 2.0f, doorH = 6.4f;

        addWoodBox(woodVerts, glm::vec3(x - DOOR_HALF_W, doorH * 0.5f + y, z - HALF_D), glm::vec3(0.35f, doorH, 1.05f), 0.30f, 0.19f, 0.11f);
        addWoodBox(woodVerts, glm::vec3(x + DOOR_HALF_W, doorH * 0.5f + y, z - HALF_D), glm::vec3(0.35f, doorH, 1.05f), 0.30f, 0.19f, 0.11f);
        addWoodBox(woodVerts, glm::vec3(x, y + doorH, z - HALF_D), glm::vec3(doorW + 0.35f, 0.35f, 1.05f), 0.30f, 0.19f, 0.11f);

        float sillY = y + 2.6f, winH = 4.2f, winCenterY = sillY + winH * 0.5f;
        float spanCenters[2] = { z - 3.9f, z + 3.9f };
        float spanLen = 5.5f;

        for (float wz : spanCenters) {
            addWoodBox(woodVerts, glm::vec3(x - HALF_W, sillY + 0.12f, wz), glm::vec3(1.05f, 0.24f, spanLen), 0.28f, 0.18f, 0.10f);
            addWoodBox(woodVerts, glm::vec3(x + HALF_W, sillY + 0.12f, wz), glm::vec3(1.05f, 0.24f, spanLen), 0.28f, 0.18f, 0.10f);

            addWoodBox(glassVerts, glm::vec3(x - HALF_W, winCenterY, wz), glm::vec3(0.14f, winH - 0.3f, spanLen - 0.3f), 0.52f, 0.86f, 0.96f);
            addWoodBox(glassVerts, glm::vec3(x + HALF_W, winCenterY, wz), glm::vec3(0.14f, winH - 0.3f, spanLen - 0.3f), 0.52f, 0.86f, 0.96f);
        }

        float roofBaseY = baseY + 11.34f;
        float upperGlassH = 3.2f;
        float upperGlassY = roofBaseY + upperGlassH * 0.5f;
        addWoodBox(glassVerts, glm::vec3(x, upperGlassY, z - HALF_D), glm::vec3(21.0f, upperGlassH, 0.18f), 0.58f, 0.90f, 0.98f);
        addWoodBox(glassVerts, glm::vec3(x, upperGlassY, z + HALF_D), glm::vec3(21.0f, upperGlassH, 0.18f), 0.58f, 0.90f, 0.98f);
    }

    // ------------------------------------------------------------------------
    // قصة 6: الداخل (4 طاولات خشبية + كاشير قارب شفيق + مشواة واحدة)
    // ------------------------------------------------------------------------
    void buildInterior(std::vector<float>& v) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 1.02f;

        float tableX[2] = { -7.8f, 7.8f };
        float tableZ[2] = { -6.0f, -0.8f };
        for (float ox : tableX) {
            for (float oz : tableZ) {
                float tx = x + ox, tz = z + oz;
                addWoodCylinder(v, glm::vec3(tx, y, tz), 0.32f, 0.32f, 1.35f, 8, 0.34f, 0.22f, 0.13f);
                addWoodCylinder(v, glm::vec3(tx, y + 1.35f, tz), 1.85f, 1.85f, 0.24f, 12, 0.62f, 0.41f, 0.23f);

                float seats[4][2] = { {-2.2f, 0.0f}, {2.2f, 0.0f}, {0.0f, -2.2f}, {0.0f, 2.2f} };
                for (auto& s : seats) {
                    float cx = tx + s[0], cz = tz + s[1];
                    addWoodCylinder(v, glm::vec3(cx, y, cz), 0.62f, 0.62f, 0.85f, 8, 0.48f, 0.31f, 0.18f);
                    addWoodBox(v, glm::vec3(cx, y + 1.30f, cz), glm::vec3(0.92f, 0.85f, 0.24f), 0.42f, 0.27f, 0.16f);
                }
            }
        }

        float boatZ = z + 3.4f;
        addWoodBox(v, glm::vec3(x, y + 0.55f, boatZ), glm::vec3(7.6f, 1.1f, 2.6f), 0.84f, 0.88f, 0.92f);
        addWoodBox(v, glm::vec3(x, y + 1.45f, boatZ), glm::vec3(8.2f, 0.85f, 3.0f), 0.92f, 0.95f, 0.98f);
        addWoodBox(v, glm::vec3(x - 4.4f, y + 1.35f, boatZ), glm::vec3(1.6f, 1.3f, 2.1f), 0.78f, 0.83f, 0.88f);
        addWoodBox(v, glm::vec3(x + 4.4f, y + 1.35f, boatZ), glm::vec3(1.6f, 1.3f, 2.1f), 0.78f, 0.83f, 0.88f);
        addWoodBox(v, glm::vec3(x + 0.8f, y + 2.25f, boatZ), glm::vec3(1.4f, 0.85f, 1.2f), 0.68f, 0.74f, 0.80f);

        addWoodBox(v, glm::vec3(x - 10.6f, y + 2.8f, z + 6.4f), glm::vec3(8.4f, 5.6f, 0.65f), 0.38f, 0.26f, 0.16f);
        addWoodBox(v, glm::vec3(x + 10.6f, y + 2.8f, z + 6.4f), glm::vec3(8.4f, 5.6f, 0.65f), 0.38f, 0.26f, 0.16f);
        addWoodBox(v, glm::vec3(x, y + 4.8f, z + 6.4f), glm::vec3(12.8f, 1.6f, 0.65f), 0.38f, 0.26f, 0.16f);

        addWoodBox(v, glm::vec3(x - 3.5f, y + 1.15f, z + 8.6f), glm::vec3(6.2f, 2.3f, 2.1f), 0.22f, 0.23f, 0.26f);
        addWoodBox(v, glm::vec3(x - 3.5f, y + 2.36f, z + 8.6f), glm::vec3(5.8f, 0.18f, 1.7f), 0.12f, 0.12f, 0.14f);
        addWoodBox(v, glm::vec3(x + 6.2f, y + 1.15f, z + 8.6f), glm::vec3(4.8f, 2.3f, 1.9f), 0.62f, 0.65f, 0.68f);
    }

    // ------------------------------------------------------------------------
    // قصة 7: بابان مزدوجان حول مفصليهما (مطابقتان لفتحة الباب 7.2)
    // ------------------------------------------------------------------------
    void buildDoubleDoors(std::vector<float>& leftDoor, std::vector<float>& rightDoor) {
        float x = centerPos.x, z = centerPos.z, y = baseY + 1.02f;
        float doorW = 3.50f, doorH = 6.2f, doorT = 0.36f;

        doorHinge[0] = glm::vec3(x - DOOR_HALF_W, y, z - HALF_D);
        addWoodBox(leftDoor, glm::vec3(doorW * 0.5f, doorH * 0.5f, 0.0f), glm::vec3(doorW, doorH, doorT), 0.45f, 0.27f, 0.15f);

        doorHinge[1] = glm::vec3(x + DOOR_HALF_W, y, z - HALF_D);
        addWoodBox(rightDoor, glm::vec3(-doorW * 0.5f, doorH * 0.5f, 0.0f), glm::vec3(doorW, doorH, doorT), 0.45f, 0.27f, 0.15f);
    }

    void uploadVAO(unsigned int& vao, unsigned int& vbo, size_t& count, const std::vector<float>& verts) {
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
    explicit KrustyKrabWoodShell(glm::vec3 center = glm::vec3(0.0f, 0.0f, 44.0f))
        : centerPos(center) {
        doorHinge[0] = doorHinge[1] = center;
    }

    void init(float groundY) {
        baseY = groundY;
        std::vector<float> woodVerts, glassVerts, doorVerts[2];

        buildWoodFloorAndExtension(woodVerts);
        buildHollowWoodWalls(woodVerts);
        buildCornerAndSidePillars(woodVerts);
        buildCurvedTrapRoof(woodVerts);
        buildFramesAndGlass(woodVerts, glassVerts);
        buildInterior(woodVerts);
        buildDoubleDoors(doorVerts[0], doorVerts[1]);

        uploadVAO(woodVAO, woodVBO, woodVertexCount, woodVerts);
        uploadVAO(glassVAO, glassVBO, glassVertexCount, glassVerts);
        for (int i = 0; i < 2; i++) {
            uploadVAO(doorVAO[i], doorVBO[i], doorVertexCount[i], doorVerts[i]);
        }
    }

    void draw(unsigned int program, bool doorOpen = false, float deltaTime = 0.0f) {
        int modelLoc = glGetUniformLocation(program, "model");
        int alphaLoc = glGetUniformLocation(program, "alpha");

        glm::mat4 identity(1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
        if (alphaLoc >= 0) glUniform1f(alphaLoc, 1.0f);

        // 1. الخشب والداخل المعتم
        glBindVertexArray(woodVAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(woodVertexCount));

        // 2. تحديث زاوية البابين بسلاسة ورسم كل ضلفة حول مفصلها
        float target = doorOpen ? 85.0f : 0.0f;
        float speed = 160.0f * std::clamp(deltaTime, 0.0f, 0.05f);
        for (int i = 0; i < 2; i++) {
            if (doorAngle[i] < target) doorAngle[i] = std::min(doorAngle[i] + speed, target);
            if (doorAngle[i] > target) doorAngle[i] = std::max(doorAngle[i] - speed, target);

            float signedAngle = (i == 0) ? glm::radians(doorAngle[i]) : glm::radians(-doorAngle[i]);
            glm::mat4 m = glm::translate(glm::mat4(1.0f), doorHinge[i]);
            m = glm::rotate(m, signedAngle, glm::vec3(0.0f, 1.0f, 0.0f));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(m));

            glBindVertexArray(doorVAO[i]);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(doorVertexCount[i]));
        }

        // 3. الزجاج الشفاف بتعطيل كتابة العمق مؤقتاً
        if (glassVertexCount > 0) {
            glDepthMask(GL_FALSE);
            if (alphaLoc >= 0) glUniform1f(alphaLoc, 0.35f);
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
            glBindVertexArray(glassVAO);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(glassVertexCount));
            if (alphaLoc >= 0) glUniform1f(alphaLoc, 1.0f);
            glDepthMask(GL_TRUE);
        }

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
        glBindVertexArray(0);
    }

    bool isNearDoor(const glm::vec3& camPos, float radius = 12.0f) const {
        glm::vec3 doorCenter(centerPos.x, baseY + 1.0f, centerPos.z - HALF_D);
        return std::hypot(camPos.x - doorCenter.x, camPos.z - doorCenter.z) < radius;
    }

    glm::vec3 resolveCollision(const glm::vec3& pos, float radius, bool doorOpen) const {
        glm::vec3 out = pos;
        float x = centerPos.x;
        float z = centerPos.z;
        float minX = x - HALF_W;
        float maxX = x + HALF_W;
        float frontZ = z - HALF_D;
        float backZ = z + HALF_D;

        if (pos.y > baseY + 11.5f) return out;

        // ---------------- 1. تصادم الجدران الخارجية ----------------
        if (out.z > backZ - radius && out.z < backZ + radius &&
            out.x > minX - radius && out.x < maxX + radius) {
            out.z = (pos.z < backZ) ? (backZ - radius) : (backZ + radius);
        }

        if (out.z > frontZ - radius && out.z < backZ + radius) {
            if (out.x > minX - radius && out.x < minX + radius) {
                out.x = (pos.x < minX) ? (minX - radius) : (minX + radius);
            }
            if (out.x > maxX - radius && out.x < maxX + radius) {
                out.x = (pos.x < maxX) ? (maxX - radius) : (maxX + radius);
            }
        }

        // الواجهة الأمامية (-Z): السماح بالمرور عبر فتحة الباب المفتوح فقط
        if (out.z > frontZ - radius && out.z < frontZ + radius &&
            out.x > minX - radius && out.x < maxX + radius) {
            bool insideDoorOpening = doorOpen &&
                (std::fabs(out.x - x) <= (DOOR_HALF_W - radius * 0.25f));
            if (!insideDoorOpening) {
                out.z = (pos.z < frontZ) ? (frontZ - radius) : (frontZ + radius);
            }
        }

        // ---------------- 2. تصادم الأثاث الداخلي ----------------
        if (out.x > minX && out.x < maxX && out.z > frontZ && out.z < backZ) {
            // أ) الـ 4 طاولات خشبية مع كراسيها
            float tableX[2] = { -7.8f, 7.8f };
            float tableZ[2] = { -6.0f, -0.8f };
            for (float ox : tableX) {
                for (float oz : tableZ) {
                    out = pushOutCircle(out, x + ox, z + oz, 2.7f, radius);
                }
            }

            // ب) كاشير قارب شفيق
            float boatZ = z + 3.4f;
            out = pushOutBox(out, x - 5.2f, x + 5.2f, boatZ - 1.5f, boatZ + 1.5f, radius);

            // ج) فواصل المطبخ الخلفية
            out = pushOutBox(out, x - 14.8f, x - 6.4f, z + 6.0f, z + 6.8f, radius);
            out = pushOutBox(out, x + 6.4f,  x + 14.8f, z + 6.0f, z + 6.8f, radius);

            // د) المشواة
            out = pushOutBox(out, x - 6.6f, x - 0.4f, z + 7.55f, z + 9.65f, radius);

            // هـ) طاولة التحضير
            out = pushOutBox(out, x + 3.8f, x + 8.6f, z + 7.65f, z + 9.55f, radius);
        }

        return out;
    }

    ~KrustyKrabWoodShell() {
        glDeleteVertexArrays(1, &woodVAO);
        glDeleteBuffers(1, &woodVBO);
        glDeleteVertexArrays(1, &glassVAO);
        glDeleteBuffers(1, &glassVBO);
        for (int i = 0; i < 2; i++) {
            glDeleteVertexArrays(1, &doorVAO[i]);
            glDeleteBuffers(1, &doorVBO[i]);
        }
    }
};
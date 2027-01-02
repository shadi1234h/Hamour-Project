#pragma once // منع تضمين الملف أكثر من مرة أثناء الترجمة
#include "libs/glad_loader_docs.h" // تحميل دوال OpenGL عبر GLAD
#include <glm/glm.hpp> // المتجهات والمصفوفات
#include <glm/gtc/matrix_transform.hpp> // دوال التحويل (translate, rotate)
#include <glm/gtc/type_ptr.hpp> // تحويل المصفوفات إلى float*
#include <vector> // مصفوفات الرؤوس
#include <cmath> // الدوال الرياضية (cos, sin, hypot, fabs, sqrt)
#include <algorithm> // std::clamp و std::min/max
#include <iterator> // std::begin و std::end

// ============================================================================
// كلاس KrustyPlazaZone (النسخة المبسّطة والواسعة + تصادمات)
// - ساحة ضخمة قريبة من المبدأ (0, 0, 12) ومساحتها واسعة.
// - منطقة طريق أسود مستطيلة ضخمة ومبسّطة.
// - طريقان متماثلان من اليمين واليسار يتجهان مباشرة نحو باب المطعم.
// - 4 طاولات خشبية خارجية مع كراسيها على يمين المطعم (+X).
// - حاويتا نفايات كبيرتان أمام المطعم وبداخل كل حاوية أكياس سوداء مستقلة.
// - تصادم كامل مع الطاولات الخارجية والكراسي وحاويتي النفايات.
// ============================================================================

class KrustyPlazaZone {
public:
    // حالة كيس نفايات واحد (جاهزة للفيزياء والتصادم مستقبلاً)
    struct TrashBagState {
        glm::vec3 pos;      // موقع الكيس في العالم
        glm::vec3 vel;      // سرعة الكيس عند التحريك مستقبلاً
        float radius;       // نصف قطر التصادم
    };

    // حالة حاوية نفايات كبيرة
    struct BinState {
        glm::vec3 pos;      // موقع الحاوية في العالم
        glm::vec3 vel;      // سرعة الحاوية (لو أردت تحريكها لاحقاً)
        float radius;       // نصف قطر التصادم
        TrashBagState bags[2]; // كيسان أسودان داخل كل حاوية
    };

private:
    unsigned int plazaVAO = 0, plazaVBO = 0; // مخزن الساحة والطرق السوداء
    size_t plazaVertexCount = 0;

    unsigned int binVAO = 0, binVBO = 0; // هندسة الحاوية الكبيرة (محلية حول الأصل)
    size_t binVertexCount = 0;

    unsigned int bagVAO = 0, bagVBO = 0; // هندسة الكيس الأسود (محلية حول الأصل)
    size_t bagVertexCount = 0;

    glm::vec3 restaurantCenter; // مركز مطعم سلطع برغر (0, 0, 44)
    glm::vec3 plazaCenter;      // مركز الساحة الأقرب للمبدأ (0, 0, 12)
    float baseY = 0.0f;         // ارتفاع الأرضية المرجعي

    BinState bins[2];           // حاويتا نفايات كبيرتان أمام المطعم

    // دفع اللاعب خارج صندوق (AABB) في المستوى الأفقي (X, Z)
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

    // دفع اللاعب خارج دائرة (مناسبة للطاولات الدائرية والكراسي)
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

    // إضافة مثلث (3 رؤوس × 6 floats: pos + color)
    void addTri(std::vector<float>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                float r, float g, float bCol) {
        float data[] = {
            a.x, a.y, a.z, r, g, bCol,
            b.x, b.y, b.z, r, g, bCol,
            c.x, c.y, c.z, r, g, bCol
        };
        v.insert(v.end(), std::begin(data), std::end(data));
    }

    // إضافة وجه رباعي من مثلثين
    void addQuad(std::vector<float>& v, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4,
                 float r, float g, float bCol) {
        addTri(v, p1, p2, p3, r, g, bCol);
        addTri(v, p1, p3, p4, r, g, bCol);
    }

    // إضافة صندوق ثلاثي الأبعاد مع تظليل خفيف لكل وجه
    void addBox(std::vector<float>& v, glm::vec3 center, glm::vec3 size,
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
        addQuad(v, p101, p001, p011, p111, r * 0.85f, g * 0.85f, bCol * 0.85f);
        addQuad(v, p001, p000, p010, p011, r * 0.92f, g * 0.92f, bCol * 0.92f);
        addQuad(v, p100, p101, p111, p110, r * 0.92f, g * 0.92f, bCol * 0.92f);
        addQuad(v, p010, p110, p111, p011, r * 1.05f, g * 1.05f, bCol * 1.05f);
        addQuad(v, p001, p101, p100, p000, r * 0.78f, g * 0.78f, bCol * 0.78f);
    }

    // إضافة أسطوانة بسيطة (لأكياس النفايات السوداء والطاولات)
    void addCylinder(std::vector<float>& v, glm::vec3 base, float rBot, float rTop,
                     float h, int segs, float r, float g, float bCol) {
        for (int i = 0; i < segs; i++) {
            float a1 = i * 6.283185f / segs;
            float a2 = (i + 1) * 6.283185f / segs;
            glm::vec3 b1(base.x + std::cos(a1) * rBot, base.y, base.z + std::sin(a1) * rBot);
            glm::vec3 b2(base.x + std::cos(a2) * rBot, base.y, base.z + std::sin(a2) * rBot);
            glm::vec3 t1(base.x + std::cos(a1) * rTop, base.y + h, base.z + std::sin(a1) * rTop);
            glm::vec3 t2(base.x + std::cos(a2) * rTop, base.y + h, base.z + std::sin(a2) * rTop);
            float shade = 0.88f + 0.12f * std::cos(a1);
            addQuad(v, b1, b2, t2, t1, r * shade, g * shade, bCol * shade);
        }
    }

    // بناء الساحة الضخمة بلون رمادي موحّد لتجنب التباين اللوني والتداخل مع البيئة
    void buildPlazaAndRoads(std::vector<float>& v) {
        float doorZ = restaurantCenter.z - 11.2f; // واجهة باب المطعم الأمامية
        float roadY = baseY + 0.06f;            // ارتفاع طفيف فوق الأرضية لتقليل التداخل

        float gR = 0.47f, gG = 0.49f, gB = 0.51f;
        float rR = 0.24f, rG = 0.26f, rB = 0.28f;

        // 1. أرضية الساحة الضخمة القريبة من المبدأ
        addBox(v, glm::vec3(plazaCenter.x, baseY - 0.10f, plazaCenter.z + 18.0f),
               glm::vec3(220.0f, 0.24f, 165.0f), gR, gG, gB);

        // 2. منطقة الطريق المستطيلة الضخمة في وسط الساحة
        addBox(v, glm::vec3(plazaCenter.x, roadY, plazaCenter.z + 4.0f),
               glm::vec3(110.0f, 0.10f, 64.0f), rR, rG, rB);

        // 3. الطريق الأيسر المؤدي إلى باب المطعم
        addBox(v, glm::vec3(restaurantCenter.x - 34.0f, roadY, doorZ - 5.0f),
               glm::vec3(68.0f, 0.10f, 11.0f), rR, rG, rB);

        // 4. الامتداد الخلفي-اليساري
        addBox(v, glm::vec3(restaurantCenter.x - 39.0f, baseY - 0.08f, restaurantCenter.z + 11.5f),
               glm::vec3(58.0f, 0.24f, 65.0f), gR, gG, gB);

        // 5. وصلة الطريق على الحافة اليسرى
        addBox(v, glm::vec3(restaurantCenter.x - 64.6f, roadY, restaurantCenter.z - 6.0f),
               glm::vec3(6.8f, 0.10f, 41.0f), rR, rG, rB);

        // 6. الطريق الأيمن المؤدي إلى باب المطعم
        addBox(v, glm::vec3(restaurantCenter.x + 34.0f, roadY, doorZ - 5.0f),
               glm::vec3(68.0f, 0.10f, 11.0f), rR, rG, rB);

        // 7. الممر الأمامي الرابط بالمدخل الرئيسي
        float bridgeStartZ = plazaCenter.z + 36.0f;
        float bridgeLen = std::fabs(doorZ - bridgeStartZ) + 6.0f;
        float bridgeCenterZ = (doorZ + bridgeStartZ) * 0.5f;
        addBox(v, glm::vec3(restaurantCenter.x, roadY, bridgeCenterZ),
               glm::vec3(16.0f, 0.10f, bridgeLen), rR, rG, rB);
    }

    // بناء حاوية نفايات كبيرة ومفتوحة من الأعلى (بإحداثيات محلية تبدأ من y = 0)
    void buildLargeBinMesh(std::vector<float>& v) {
        float w = 5.2f, h = 3.4f, d = 3.2f, wallT = 0.28f;

        addBox(v, glm::vec3(0.0f, 0.15f, 0.0f), glm::vec3(w, 0.30f, d), 0.20f, 0.38f, 0.24f);
        addBox(v, glm::vec3(0.0f, h * 0.5f, -d * 0.5f + wallT * 0.5f), glm::vec3(w, h, wallT), 0.24f, 0.46f, 0.28f);
        addBox(v, glm::vec3(0.0f, h * 0.5f,  d * 0.5f - wallT * 0.5f), glm::vec3(w, h, wallT), 0.24f, 0.46f, 0.28f);
        addBox(v, glm::vec3(-w * 0.5f + wallT * 0.5f, h * 0.5f, 0.0f), glm::vec3(wallT, h, d), 0.22f, 0.42f, 0.26f);
        addBox(v, glm::vec3( w * 0.5f - wallT * 0.5f, h * 0.5f, 0.0f), glm::vec3(wallT, h, d), 0.22f, 0.42f, 0.26f);
    }

    // بناء كيس نفايات أسود كبير (بإحداثيات محلية تبدأ من y = 0)
    void buildTrashBagMesh(std::vector<float>& v) {
        addCylinder(v, glm::vec3(0.0f, 0.0f, 0.0f), 0.95f, 1.15f, 1.9f, 10, 0.08f, 0.08f, 0.10f);
        addCylinder(v, glm::vec3(0.0f, 1.90f, 0.0f), 1.15f, 0.35f, 0.75f, 10, 0.06f, 0.06f, 0.08f);
    }

    // بناء 4 طاولات خشبية خارجية مع كراسيها على يمين المطعم (+X)
    void buildRightSideTables(std::vector<float>& v) {
        float y = baseY + 0.08f;
        float rightBaseX = restaurantCenter.x + 24.5f;
        float tableOffsets[4][2] = {
            {  0.0f, -6.5f },
            {  0.0f,  6.5f },
            { 10.5f, -6.5f },
            { 10.5f,  6.5f }
        };

        for (auto& off : tableOffsets) {
            float tx = rightBaseX + off[0];
            float tz = restaurantCenter.z + off[1];

            addCylinder(v, glm::vec3(tx, y, tz), 0.30f, 0.30f, 1.30f, 8, 0.34f, 0.22f, 0.13f);
            addCylinder(v, glm::vec3(tx, y + 1.30f, tz), 1.80f, 1.80f, 0.22f, 12, 0.62f, 0.41f, 0.23f);

            float seatOffsets[4][2] = { {-2.2f, 0.0f}, {2.2f, 0.0f}, {0.0f, -2.2f}, {0.0f, 2.2f} };
            for (auto& s : seatOffsets) {
                float cx = tx + s[0];
                float cz = tz + s[1];
                addCylinder(v, glm::vec3(cx, y, cz), 0.58f, 0.58f, 0.85f, 8, 0.48f, 0.31f, 0.18f);
                addBox(v, glm::vec3(cx, y + 1.28f, cz), glm::vec3(0.90f, 0.82f, 0.24f), 0.42f, 0.27f, 0.16f);
            }
        }
    }

    // رفع مصفوفة الرؤوس إلى GPU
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
    KrustyPlazaZone(glm::vec3 krustyCenter = glm::vec3(0.0f, 0.0f, 44.0f),
                    glm::vec3 plazaOrigin = glm::vec3(0.0f, 0.0f, 12.0f))
        : restaurantCenter(krustyCenter), plazaCenter(plazaOrigin) {}

    void init(float groundY) {
        baseY = groundY;
        float backBinZ = restaurantCenter.z + 15.8f;

        bins[0].pos = glm::vec3(restaurantCenter.x - 11.5f, baseY + 0.08f, backBinZ);
        bins[0].vel = glm::vec3(0.0f);
        bins[0].radius = 2.8f;
        bins[0].bags[0] = { bins[0].pos + glm::vec3(-1.1f, 0.35f, 0.0f), glm::vec3(0.0f), 1.15f };
        bins[0].bags[1] = { bins[0].pos + glm::vec3( 1.1f, 0.35f, 0.0f), glm::vec3(0.0f), 1.15f };

        bins[1].pos = glm::vec3(restaurantCenter.x + 11.5f, baseY + 0.08f, backBinZ);
        bins[1].vel = glm::vec3(0.0f);
        bins[1].radius = 2.8f;
        bins[1].bags[0] = { bins[1].pos + glm::vec3(-1.1f, 0.35f, 0.0f), glm::vec3(0.0f), 1.15f };
        bins[1].bags[1] = { bins[1].pos + glm::vec3( 1.1f, 0.35f, 0.0f), glm::vec3(0.0f), 1.15f };

        std::vector<float> plazaVerts, binVerts, bagVerts;
        buildPlazaAndRoads(plazaVerts);
        buildRightSideTables(plazaVerts);
        buildLargeBinMesh(binVerts);
        buildTrashBagMesh(bagVerts);

        uploadVAO(plazaVAO, plazaVBO, plazaVertexCount, plazaVerts);
        uploadVAO(binVAO, binVBO, binVertexCount, binVerts);
        uploadVAO(bagVAO, bagVBO, bagVertexCount, bagVerts);
    }

    // تصادم اللاعب مع الطاولات الخارجية الأربع (مع كراسيها) وحاويتي النفايات الكبيرتين
    glm::vec3 resolveCollision(const glm::vec3& pos, float radius = 1.4f) const {
        glm::vec3 out = pos;
        if (pos.y > baseY + 6.0f || pos.y < baseY - 1.0f) return out;

        // 1. تصادم الـ 4 طاولات الخارجية مع كراسيها على يمين المطعم (+X)
        float rightBaseX = restaurantCenter.x + 24.5f;
        float tableOffsets[4][2] = {
            {  0.0f, -6.5f },
            {  0.0f,  6.5f },
            { 10.5f, -6.5f },
            { 10.5f,  6.5f }
        };
        for (auto& off : tableOffsets) {
            float tx = rightBaseX + off[0];
            float tz = restaurantCenter.z + off[1];
            out = pushOutCircle(out, tx, tz, 2.7f, radius);
        }

        // 2. تصادم حاويتي النفايات الكبيرتين (بعرض 5.2 وعمق 3.2)
        float halfW = 5.2f * 0.5f;
        float halfD = 3.2f * 0.5f;
        for (const auto& bin : bins) {
            out = pushOutBox(out, bin.pos.x - halfW, bin.pos.x + halfW,
                             bin.pos.z - halfD, bin.pos.z + halfD, radius);
        }

        return out;
    }

    // تحديث اختياري لتحريك أكياس النفايات مع اللاعب في المستقبل (معطّل افتراضياً)
    void updateTrashBags(const glm::vec3& playerPos, float playerRadius, float deltaTime,
                         bool moveBagsEnabled = false, bool* outBagMoved = nullptr) {
        if (outBagMoved) *outBagMoved = false;
        if (!moveBagsEnabled) return;

        float dt = std::clamp(deltaTime, 0.0f, 0.05f);
        float damping = std::pow(0.20f, dt);

        for (auto& bin : bins) {
            for (auto& bag : bin.bags) {
                glm::vec2 delta(bag.pos.x - playerPos.x, bag.pos.z - playerPos.z);
                float dist = std::hypot(delta.x, delta.y);
                float minDist = bag.radius + playerRadius;

                if (dist < minDist && dist > 0.0001f) {
                    glm::vec2 normal = delta / dist;
                    bag.pos.x += normal.x * (minDist - dist);
                    bag.pos.z += normal.y * (minDist - dist);
                    bag.vel.x += normal.x * 16.0f;
                    bag.vel.z += normal.y * 16.0f;
                    if (outBagMoved) *outBagMoved = true;
                }

                bag.pos.x += bag.vel.x * dt;
                bag.pos.z += bag.vel.z * dt;
                bag.vel.x *= damping;
                bag.vel.z *= damping;
            }
        }
    }

    void draw(unsigned int program) const {
        int modelLoc = glGetUniformLocation(program, "model");
        int alphaLoc = glGetUniformLocation(program, "alpha");
        if (alphaLoc >= 0) glUniform1f(alphaLoc, 1.0f);

        // 1. رسم الساحة الضخمة والطرق السوداء والطاولات الخارجية
        glm::mat4 identity(1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
        glBindVertexArray(plazaVAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(plazaVertexCount));

        // 2. رسم الحاويتين الكبيرتين والأكياس السوداء بداخلهما
        for (const auto& bin : bins) {
            glm::mat4 binModel = glm::translate(glm::mat4(1.0f), bin.pos);
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(binModel));
            glBindVertexArray(binVAO);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(binVertexCount));

            for (const auto& bag : bin.bags) {
                glm::mat4 bagModel = glm::translate(glm::mat4(1.0f), bag.pos);
                glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(bagModel));
                glBindVertexArray(bagVAO);
                glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(bagVertexCount));
            }
        }

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(identity));
        glBindVertexArray(0);
    }

    ~KrustyPlazaZone() {
        glDeleteVertexArrays(1, &plazaVAO);
        glDeleteBuffers(1, &plazaVBO);
        glDeleteVertexArrays(1, &binVAO);
        glDeleteBuffers(1, &binVBO);
        glDeleteVertexArrays(1, &bagVAO);
        glDeleteBuffers(1, &bagVBO);
    }
};
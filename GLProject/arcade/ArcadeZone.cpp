#include "ArcadeZone.h"

ArcadeZone::ArcadeZone(glm::vec2 centerXZ)
    : m_centerXZ(centerXZ)
{
    // أسماك موزعة لتسبح فوق كامل المدينة
    m_fish = {
        {glm::vec2(0.0f, -5.0f), 46.0f, 24.0f, 0.30f, 0.0f, 16.0f, 1.65f, 0},
        {glm::vec2(-8.0f, -12.0f), 40.0f, 28.0f, 0.25f, 1.5f, 21.0f, 1.95f, 1},
        {glm::vec2(15.0f, 2.0f), 52.0f, 26.0f, 0.22f, 2.8f, 15.0f, 1.55f, 2},
        {glm::vec2(35.0f, -18.0f), 44.0f, 30.0f, 0.28f, 4.1f, 24.0f, 1.80f, 0},
        {glm::vec2(-22.0f, 5.0f), 38.0f, 22.0f, 0.32f, 5.2f, 19.0f, 1.70f, 1},
        {glm::vec2(55.0f, -28.0f), 34.0f, 24.0f, 0.35f, 0.9f, 17.0f, 1.85f, 2},
        {glm::vec2(5.0f, 15.0f), 56.0f, 20.0f, 0.24f, 3.6f, 25.0f, 1.60f, 0},
        {glm::vec2(22.0f, -25.0f), 48.0f, 32.0f, 0.26f, 4.8f, 18.0f, 2.00f, 1}};
}

ArcadeZone::~ArcadeZone()
{
    Mesh *all[] = {
        &m_padMesh, &m_padSupportMesh, &m_rocketMesh, &m_flameMesh,
        &m_rideStandMesh, &m_wheelMesh, &m_seatMeshA, &m_seatMeshB, &m_coralMesh,
        &m_fishMesh[0], &m_fishMesh[1], &m_fishMesh[2]};
    for (Mesh *m : all)
    {
        if (m->vbo)
            glDeleteBuffers(1, &m->vbo);
        if (m->vao)
            glDeleteVertexArrays(1, &m->vao);
    }
}

void ArcadeZone::triggerLaunch()
{
    m_launched = true;
    m_rocketTime = 0.0f;
    m_rocketY = m_groundY + 3.0f;
    m_rocketSineX = 0.0f;
    m_rocketTiltZ = 0.0f;
    m_flameScale = 1.0f;
}

void ArcadeZone::addTri(std::vector<float> &v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 col)
{
    glm::vec3 p[3] = {a, b, c};
    for (const auto &q : p)
    {
        v.insert(v.end(), {q.x, q.y, q.z, col.x, col.y, col.z});
    }
}

void ArcadeZone::addQuad(std::vector<float> &v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 col)
{
    addTri(v, a, b, c, col);
    addTri(v, a, c, d, col);
}

void ArcadeZone::addBox(std::vector<float> &v, glm::vec3 c, glm::vec3 sz, glm::vec3 col)
{
    float hx = sz.x * 0.5f, hy = sz.y * 0.5f, hz = sz.z * 0.5f;
    glm::vec3 p000 = c + glm::vec3(-hx, -hy, hz);
    glm::vec3 p100 = c + glm::vec3(hx, -hy, hz);
    glm::vec3 p110 = c + glm::vec3(hx, hy, hz);
    glm::vec3 p010 = c + glm::vec3(-hx, hy, hz);
    glm::vec3 p001 = c + glm::vec3(-hx, -hy, -hz);
    glm::vec3 p101 = c + glm::vec3(hx, -hy, -hz);
    glm::vec3 p111 = c + glm::vec3(hx, hy, -hz);
    glm::vec3 p011 = c + glm::vec3(-hx, hy, -hz);

    addQuad(v, p000, p100, p110, p010, col);
    addQuad(v, p101, p001, p011, p111, col * 0.82f);
    addQuad(v, p001, p000, p010, p011, col * 0.88f);
    addQuad(v, p100, p101, p111, p110, col * 0.88f);
    addQuad(v, p010, p110, p111, p011, col * 1.05f);
    addQuad(v, p001, p101, p100, p000, col * 0.72f);
}

// مقعد مفتوح (مقعد + ظهر + حاجزان جانبيان + شريط أمان + ذراع تعليق)
void ArcadeZone::addSeatUnit(std::vector<float> &v, glm::vec3 col)
{
    addBox(v, glm::vec3(0.0f, 1.45f, 0.0f), glm::vec3(0.35f, 1.5f, 0.35f), glm::vec3(0.86f, 0.89f, 0.93f));
    addBox(v, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(3.4f, 0.35f, 2.5f), col * 0.86f);
    addBox(v, glm::vec3(0.0f, 1.08f, -1.1f), glm::vec3(3.4f, 1.85f, 0.32f), col);
    addBox(v, glm::vec3(-1.55f, 0.78f, 0.0f), glm::vec3(0.30f, 1.15f, 2.3f), col * 1.05f);
    addBox(v, glm::vec3(1.55f, 0.78f, 0.0f), glm::vec3(0.30f, 1.15f, 2.3f), col * 1.05f);
    addBox(v, glm::vec3(0.0f, 0.85f, 1.1f), glm::vec3(3.0f, 0.22f, 0.22f), glm::vec3(0.98f, 0.86f, 0.30f));
}

void ArcadeZone::addBeamBetween(std::vector<float> &v, glm::vec3 p1, glm::vec3 p2, float thickness, glm::vec3 col)
{
    glm::vec3 dir = p2 - p1;
    float len = glm::length(dir);
    if (len < 0.0001f)
        return;
    dir /= len;

    glm::vec3 ref = (std::fabs(dir.z) < 0.9f) ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 right = glm::normalize(glm::cross(ref, dir)) * (thickness * 0.5f);
    glm::vec3 fwd = glm::normalize(glm::cross(dir, right)) * (thickness * 0.5f);

    glm::vec3 a1 = p1 - right - fwd, a2 = p1 + right - fwd, a3 = p1 + right + fwd, a4 = p1 - right + fwd;
    glm::vec3 b1 = p2 - right - fwd, b2 = p2 + right - fwd, b3 = p2 + right + fwd, b4 = p2 - right + fwd;

    addQuad(v, a1, a2, b2, b1, col);
    addQuad(v, a2, a3, b3, b2, col * 0.92f);
    addQuad(v, a3, a4, b4, b3, col * 0.85f);
    addQuad(v, a4, a1, b1, b4, col * 0.78f);
}

void ArcadeZone::addCylinder(std::vector<float> &v, glm::vec3 base, float r0, float r1, float h, int segs, glm::vec3 col)
{
    for (int i = 0; i < segs; i++)
    {
        float a1 = i * 6.28318f / segs;
        float a2 = (i + 1) * 6.28318f / segs;
        glm::vec3 b1 = base + glm::vec3(std::cos(a1) * r0, 0.0f, std::sin(a1) * r0);
        glm::vec3 b2 = base + glm::vec3(std::cos(a2) * r0, 0.0f, std::sin(a2) * r0);
        glm::vec3 t1 = base + glm::vec3(std::cos(a1) * r1, h, std::sin(a1) * r1);
        glm::vec3 t2 = base + glm::vec3(std::cos(a2) * r1, h, std::sin(a2) * r1);
        addQuad(v, b1, b2, t2, t1, col * (0.82f + 0.18f * std::cos(a1)));
    }
}

void ArcadeZone::addSeaweed(std::vector<float> &v, glm::vec3 base, float h, glm::vec3 col)
{
    float w = 0.45f;
    glm::vec3 p1 = base + glm::vec3(-w, 0.0f, 0.0f);
    glm::vec3 p2 = base + glm::vec3(w, 0.0f, 0.0f);
    glm::vec3 p3 = base + glm::vec3(w * 0.7f + 0.35f, h * 0.5f, 0.2f);
    glm::vec3 p4 = base + glm::vec3(-w * 0.7f + 0.35f, h * 0.5f, 0.2f);
    glm::vec3 top = base + glm::vec3(-0.15f, h, -0.1f);
    addQuad(v, p1, p2, p3, p4, col * 0.85f);
    addTri(v, p4, p3, top, col * 1.1f);
}

void ArcadeZone::uploadMesh(Mesh &m, const std::vector<float> &v)
{
    m.vertexCount = static_cast<int>(v.size() / 6);
    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void ArcadeZone::init(float groundY)
{
    m_groundY = groundY;
    m_rocketY = m_groundY + 3.0f;

    // 1. منصة الإطلاق ودعاماتها
    std::vector<float> pad;
    addCylinder(pad, glm::vec3(0.0f, 0.0f, 0.0f), 13.0f, 11.4f, 3.0f, 24, glm::vec3(0.32f, 0.38f, 0.44f));
    uploadMesh(m_padMesh, pad);

    std::vector<float> supports;
    for (int i = 0; i < 4; i++)
    {
        float ang = i * 1.570796f;
        float sx = std::cos(ang) * 9.8f;
        float sz = std::sin(ang) * 9.8f;
        addBox(supports, glm::vec3(sx, 3.0f, sz), glm::vec3(1.8f, 6.0f, 1.8f), glm::vec3(0.92f, 0.72f, 0.22f));
    }
    uploadMesh(m_padSupportMesh, supports);

    // 2. الصاروخ وشعلته
    std::vector<float> rocket;
    addCylinder(rocket, glm::vec3(0.0f, 0.0f, 0.0f), 2.5f, 2.5f, 11.0f, 18, glm::vec3(0.92f, 0.28f, 0.24f));
    addCylinder(rocket, glm::vec3(0.0f, 11.0f, 0.0f), 2.5f, 0.10f, 5.0f, 18, glm::vec3(0.98f, 0.82f, 0.22f));
    addBox(rocket, glm::vec3(2.9f, 2.2f, 0.0f), glm::vec3(2.1f, 4.4f, 0.5f), glm::vec3(0.20f, 0.62f, 0.88f));
    addBox(rocket, glm::vec3(-2.9f, 2.2f, 0.0f), glm::vec3(2.1f, 4.4f, 0.5f), glm::vec3(0.20f, 0.62f, 0.88f));
    addBox(rocket, glm::vec3(0.0f, 7.4f, 2.3f), glm::vec3(1.6f, 1.6f, 0.55f), glm::vec3(0.75f, 0.95f, 1.0f));
    uploadMesh(m_rocketMesh, rocket);

    std::vector<float> flame;
    addCylinder(flame, glm::vec3(0.0f, -5.2f, 0.0f), 0.7f, 2.2f, 5.2f, 12, glm::vec3(1.0f, 0.68f, 0.18f));
    uploadMesh(m_flameMesh, flame);

    // 3. الدولاب المائي العملاق (جنب المنصة على اليمين، بإحداثيات محلية بالنسبة لـ zoneBase)
    const glm::vec3 wheelCenter(34.0f, 18.5f, 0.0f);
    const float outerR = 15.5f;
    const float innerR = 9.5f;

    std::vector<float> stand;
    addBox(stand, glm::vec3(wheelCenter.x, 0.8f, wheelCenter.z), glm::vec3(24.0f, 1.6f, 5.5f), glm::vec3(0.28f, 0.34f, 0.40f));
    addBeamBetween(stand, glm::vec3(wheelCenter.x - 10.5f, 0.8f, wheelCenter.z - 2.2f), wheelCenter, 1.3f, glm::vec3(0.22f, 0.66f, 0.82f));
    addBeamBetween(stand, glm::vec3(wheelCenter.x + 10.5f, 0.8f, wheelCenter.z - 2.2f), wheelCenter, 1.3f, glm::vec3(0.22f, 0.66f, 0.82f));
    addBeamBetween(stand, glm::vec3(wheelCenter.x - 10.5f, 0.8f, wheelCenter.z + 2.2f), wheelCenter, 1.3f, glm::vec3(0.22f, 0.66f, 0.82f));
    addBeamBetween(stand, glm::vec3(wheelCenter.x + 10.5f, 0.8f, wheelCenter.z + 2.2f), wheelCenter, 1.3f, glm::vec3(0.22f, 0.66f, 0.82f));
    addBox(stand, wheelCenter, glm::vec3(2.2f, 2.2f, 7.2f), glm::vec3(0.96f, 0.78f, 0.24f));
    uploadMesh(m_rideStandMesh, stand);

    // الحلقة الدوّارة بالعرض (XY) + أذرع (المقاعد تُعلّق شاقولياً في draw)
    std::vector<float> wheel;
    const int segs = 24;
    for (int i = 0; i < segs; i++)
    {
        float a1 = i * 6.28318f / segs;
        float a2 = (i + 1) * 6.28318f / segs;

        glm::vec3 p1(std::cos(a1) * outerR, std::sin(a1) * outerR, 0.0f);
        glm::vec3 p2(std::cos(a2) * outerR, std::sin(a2) * outerR, 0.0f);
        glm::vec3 q1(std::cos(a1) * innerR, std::sin(a1) * innerR, 0.0f);
        glm::vec3 q2(std::cos(a2) * innerR, std::sin(a2) * innerR, 0.0f);

        glm::vec3 rimCol = (i % 2 == 0) ? glm::vec3(0.96f, 0.44f, 0.56f) : glm::vec3(0.98f, 0.84f, 0.26f);
        addBeamBetween(wheel, p1 + glm::vec3(0, 0, 1.6f), p2 + glm::vec3(0, 0, 1.6f), 0.85f, rimCol);
        addBeamBetween(wheel, p1 + glm::vec3(0, 0, -1.6f), p2 + glm::vec3(0, 0, -1.6f), 0.85f, rimCol);
        addBeamBetween(wheel, q1, q2, 0.55f, glm::vec3(0.30f, 0.80f, 0.90f));
    }

    const int cabins = 8;
    for (int s = 0; s < cabins; s++)
    {
        float ang = s * 6.28318f / cabins;
        glm::vec3 tip(std::cos(ang) * outerR, std::sin(ang) * outerR, 0.0f);
        addBeamBetween(wheel, glm::vec3(0, 0, 1.5f), tip + glm::vec3(0, 0, 1.5f), 0.65f, glm::vec3(0.90f, 0.92f, 0.96f));
        addBeamBetween(wheel, glm::vec3(0, 0, -1.5f), tip + glm::vec3(0, 0, -1.5f), 0.65f, glm::vec3(0.90f, 0.92f, 0.96f));
    }
    uploadMesh(m_wheelMesh, wheel);

    // وحدتا مقعد مفتوح بلونين متناوبين
    std::vector<float> seatA;
    addSeatUnit(seatA, glm::vec3(0.96f, 0.44f, 0.56f));
    uploadMesh(m_seatMeshA, seatA);

    std::vector<float> seatB;
    addSeatUnit(seatB, glm::vec3(0.24f, 0.82f, 0.92f));
    uploadMesh(m_seatMeshB, seatB);

    // 4. شعب مرجانية وأعشاب بحرية موزعة عشوائياً على كامل المدينة
    std::vector<float> coral;
    const glm::vec3 coralCols[4] = {
        {0.92f, 0.45f, 0.52f},
        {0.95f, 0.62f, 0.25f},
        {0.58f, 0.42f, 0.84f},
        {0.28f, 0.78f, 0.66f}};
    const glm::vec3 weedCols[2] = {
        {0.16f, 0.60f, 0.34f},
        {0.24f, 0.72f, 0.40f}};

    std::srand(1234);
    for (int i = 0; i < 48; i++)
    {
        float wx = -95.0f + (std::rand() % 190);
        float wz = -65.0f + (std::rand() % 120);
        if (wz > 1.5f && wz < 16.5f)
            wz += 17.0f;

        if (i % 2 == 0)
        {
            float h = 2.8f + (std::rand() % 24) * 0.12f;
            float r = 0.7f + (std::rand() % 8) * 0.08f;
            glm::vec3 col = coralCols[i % 4];
            addCylinder(coral, glm::vec3(wx, 0.0f, wz), r, r * 0.55f, h, 7, col);
            addCylinder(coral, glm::vec3(wx + r * 0.5f, h * 0.45f, wz), r * 0.5f, r * 0.25f, h * 0.55f, 6, col * 1.08f);
        }
        else
        {
            float h = 3.4f + (std::rand() % 28) * 0.15f;
            addSeaweed(coral, glm::vec3(wx, 0.0f, wz), h, weedCols[i % 2]);
            addSeaweed(coral, glm::vec3(wx + 0.6f, 0.0f, wz + 0.4f), h * 0.8f, weedCols[(i + 1) % 2]);
        }
    }
    uploadMesh(m_coralMesh, coral);

    // 5. الأسماك المتحركة
    const glm::vec3 fishCols[3] = {
        {0.98f, 0.54f, 0.18f},
        {0.24f, 0.82f, 0.90f},
        {0.96f, 0.86f, 0.26f}};
    for (int i = 0; i < 3; i++)
    {
        std::vector<float> f;
        addBox(f, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(2.4f, 0.95f, 0.85f), fishCols[i]);
        addBox(f, glm::vec3(1.1f, 0.0f, 0.0f), glm::vec3(0.7f, 0.65f, 0.55f), fishCols[i] * 1.08f);
        addBox(f, glm::vec3(-1.55f, 0.0f, 0.0f), glm::vec3(0.95f, 1.35f, 0.24f), fishCols[i] * 0.82f);
        uploadMesh(m_fishMesh[i], f);
    }
}

void ArcadeZone::update(float dt)
{
    dt = glm::clamp(dt, 0.0f, 0.05f);
    m_time += dt;

    // دوران الدولاب العملاق بالعرض (حول محور Z)
    m_wheelAngle += 0.45f * dt;

    // سباحة الأسماك فوق كامل المدينة
    for (auto &fish : m_fish)
    {
        fish.angle += fish.speed * dt;
    }

    // صعود الصاروخ بمسار Sine Wave مع ميلان يتبع المشتقة
    if (m_launched)
    {
        m_rocketTime += dt;
        const float climbSpeed = 13.0f;
        const float amplitude = 4.5f;
        const float frequency = 2.0f;

        m_rocketY = (m_groundY + 3.0f) + m_rocketTime * climbSpeed;
        m_rocketSineX = std::sin(m_rocketTime * frequency) * amplitude;

        float dxdt = std::cos(m_rocketTime * frequency) * amplitude * frequency;
        m_rocketTiltZ = -std::atan(dxdt / climbSpeed);
        m_flameScale = 0.85f + 0.35f * std::sin(m_rocketTime * 28.0f);

        if (m_rocketY > m_groundY + m_maxRocketY)
        {
            triggerLaunch();
        }
    }
}

void ArcadeZone::drawMesh(GLint modelLoc, const Mesh &m, const glm::mat4 &mat)
{
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(mat));
    glBindVertexArray(m.vao);
    glDrawArrays(GL_TRIANGLES, 0, m.vertexCount);
}

void ArcadeZone::draw(GLuint envProgram, const glm::mat4 &baseModel)
{
    GLint modelLoc = glGetUniformLocation(envProgram, "model");
    glm::mat4 zoneBase = glm::translate(baseModel, glm::vec3(m_centerXZ.x, m_groundY, m_centerXZ.y));

    // الشعب المرجانية والأعشاب على كامل المدينة
    drawMesh(modelLoc, m_coralMesh, baseModel);

    // المنصة والدعامات وحوامل الدولاب
    drawMesh(modelLoc, m_padMesh, zoneBase);
    drawMesh(modelLoc, m_padSupportMesh, zoneBase);
    drawMesh(modelLoc, m_rideStandMesh, zoneBase);

    // الدولاب المائي العملاق جنب المنصة على اليمين
    const glm::vec3 wheelCenter(34.0f, 18.5f, 0.0f);
    const float outerR = 15.5f;
    glm::mat4 wheelMat = glm::translate(zoneBase, wheelCenter);
    wheelMat = glm::rotate(wheelMat, m_wheelAngle, glm::vec3(0.0f, 0.0f, 1.0f));
    drawMesh(modelLoc, m_wheelMesh, wheelMat);

    // تعليق 8 مقاعد مفتوحة تبقى شاقولية أثناء دوران الدولاب
    const int seats = 8;
    for (int s = 0; s < seats; s++)
    {
        float ang = s * 6.28318f / seats + m_wheelAngle;
        glm::vec3 anchor = wheelCenter + glm::vec3(std::cos(ang) * outerR, std::sin(ang) * outerR, 0.0f);
        glm::mat4 seatMat = glm::translate(zoneBase, anchor - glm::vec3(0.0f, 2.2f, 0.0f));
        drawMesh(modelLoc, (s % 2 == 0) ? m_seatMeshA : m_seatMeshB, seatMat);
    }

    // الصاروخ وشعلته
    glm::mat4 rocketMat = glm::translate(zoneBase, glm::vec3(m_rocketSineX, m_rocketY - m_groundY, 0.0f));
    rocketMat = glm::rotate(rocketMat, m_rocketTiltZ, glm::vec3(0.0f, 0.0f, 1.0f));
    drawMesh(modelLoc, m_rocketMesh, rocketMat);

    if (m_launched)
    {
        glm::mat4 flameMat = glm::scale(rocketMat, glm::vec3(1.0f, m_flameScale, 1.0f));
        drawMesh(modelLoc, m_flameMesh, flameMat);
    }

    // الأسماك تسبح فوق كامل المدينة
    for (const auto &fish : m_fish)
    {
        float fx = fish.orbitCenter.x + std::cos(fish.angle) * fish.radiusX;
        float fz = fish.orbitCenter.y + std::sin(fish.angle) * fish.radiusZ;
        float fy = fish.baseY + std::sin(m_time * 1.8f + fish.angle) * 0.9f;

        float tx = -std::sin(fish.angle) * fish.radiusX;
        float tz = std::cos(fish.angle) * fish.radiusZ;
        float yaw = std::atan2(-tz, tx);

        glm::mat4 fm = glm::translate(baseModel, glm::vec3(fx, fy, fz));
        fm = glm::rotate(fm, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
        fm = glm::scale(fm, glm::vec3(fish.scale));
        drawMesh(modelLoc, m_fishMesh[fish.colorIdx], fm);
    }

    glBindVertexArray(0);
}

// ==========================================
// دوال التصادم لمنصة الصاروخ والدولاب المائي
// ==========================================

bool ArcadeZone::checkCollision(const glm::vec3 &pos, float playerRadius) const
{
    glm::vec2 localXZ(pos.x - m_centerXZ.x, pos.z - m_centerXZ.y);
    float localY = pos.y - m_groundY;

    // 1. منصة الصاروخ (أسطوانة نصف قطرها السفلي 13.0 وارتفاع الدعامات 6.0)
    float distPad = glm::length(localXZ);
    if (localY >= -1.0f && localY <= 6.5f)
    {
        if (distPad < (13.0f + playerRadius))
            return true;
    }

    // 2. قاعدة وحامل الدولاب المائي (الملاهي)
    glm::vec2 wheelCenterXZ(34.0f, 0.0f);
    float dx = std::fabs(localXZ.x - wheelCenterXZ.x);
    float dz = std::fabs(localXZ.y - wheelCenterXZ.y);

    // صندوق القاعدة
    if (localY >= -1.0f && localY <= 2.5f)
    {
        if (dx < (12.0f + playerRadius) && dz < (2.75f + playerRadius))
            return true;
    }

    // جسم الدولاب الدائري والمقاعد
    if (localY > 2.5f && localY <= 35.0f)
    {
        float dy = localY - 18.5f;
        float distInWheelPlane = std::sqrt(dx * dx + dy * dy);
        if (distInWheelPlane < (16.0f + playerRadius) && dz < (3.2f + playerRadius))
            return true;
    }

    return false;
}

glm::vec3 ArcadeZone::resolveCollision(const glm::vec3 &pos, float playerRadius) const
{
    glm::vec3 result = pos;
    glm::vec2 localXZ(result.x - m_centerXZ.x, result.z - m_centerXZ.y);
    float localY = result.y - m_groundY;

    // 1. دفع اللاعب خارج منصة الصاروخ (Cylinder Push Out)
    if (localY >= -1.0f && localY <= 6.5f)
    {
        float padRadius = 13.0f + playerRadius;
        float dist = glm::length(localXZ);
        if (dist < padRadius)
        {
            if (dist < 0.001f)
                localXZ = glm::vec2(padRadius, 0.0f);
            else
                localXZ = (localXZ / dist) * padRadius;

            result.x = m_centerXZ.x + localXZ.x;
            result.z = m_centerXZ.y + localXZ.y;
        }
    }

    // 2. دفع اللاعب خارج قاعدة وحامل الدولاب المائي (AABB Push Out)
    float halfX = 12.0f + playerRadius;
    float halfZ = 3.2f + playerRadius;

    if (localY >= -1.0f && localY <= 35.0f)
    {
        float relX = localXZ.x - 34.0f;
        float relZ = localXZ.y - 0.0f;

        if (std::fabs(relX) < halfX && std::fabs(relZ) < halfZ)
        {
            float dy = localY - 18.5f;
            bool hitsBase = (localY <= 2.5f);
            bool hitsWheel = (localY > 2.5f && std::sqrt(relX * relX + dy * dy) < (16.0f + playerRadius));

            if (hitsBase || hitsWheel)
            {
                float penX = halfX - std::fabs(relX);
                float penZ = halfZ - std::fabs(relZ);

                if (penX < penZ)
                    result.x += (relX >= 0.0f ? penX : -penX);
                else
                    result.z += (relZ >= 0.0f ? penZ : -penZ);
            }
        }
    }

    return result;
}
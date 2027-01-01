#pragma once
#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>

class ArcadeZone
{
public:
    explicit ArcadeZone(glm::vec2 centerXZ = glm::vec2(78.0f, -32.0f));
    ~ArcadeZone();

    void init(float groundY);
    void update(float dt);
    void draw(GLuint envProgram, const glm::mat4 &baseModel = glm::mat4(1.0f));
    void triggerLaunch();

    // دوال التصادم لمنصة الصاروخ والدولاب المائي (الملاهي)
    bool checkCollision(const glm::vec3 &pos, float playerRadius = 1.5f) const;
    glm::vec3 resolveCollision(const glm::vec3 &pos, float playerRadius = 1.5f) const;

private:
    struct Mesh
    {
        GLuint vao = 0;
        GLuint vbo = 0;
        int vertexCount = 0;
    };

    struct FishAgent
    {
        glm::vec2 orbitCenter;
        float radiusX;
        float radiusZ;
        float speed;
        float angle;
        float baseY;
        float scale;
        int colorIdx;
    };

    glm::vec2 m_centerXZ;
    float m_groundY = 0.0f;
    float m_time = 0.0f;

    // حركة الصاروخ وفق Sine Wave نحو الأعلى
    bool m_launched = true;
    float m_rocketTime = 0.0f;
    float m_rocketY = 0.0f;
    float m_rocketSineX = 0.0f;
    float m_rocketTiltZ = 0.0f;
    float m_flameScale = 1.0f;
    float m_maxRocketY = 120.0f;

    // دوران الدولاب المائي العملاق (بمستوى XY حول محور Z)
    float m_wheelAngle = 0.0f;

    // شبكات الرسم اليدوية (موقع + لون)
    Mesh m_padMesh;
    Mesh m_padSupportMesh;
    Mesh m_rocketMesh;
    Mesh m_flameMesh;
    Mesh m_rideStandMesh;
    Mesh m_wheelMesh;
    Mesh m_seatMeshA;
    Mesh m_seatMeshB;
    Mesh m_coralMesh;
    Mesh m_fishMesh[3];

    std::vector<FishAgent> m_fish;

    void addTri(std::vector<float> &v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 col);
    void addQuad(std::vector<float> &v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 col);
    void addBox(std::vector<float> &v, glm::vec3 center, glm::vec3 size, glm::vec3 col);
    void addSeatUnit(std::vector<float> &v, glm::vec3 col);
    void addBeamBetween(std::vector<float> &v, glm::vec3 p1, glm::vec3 p2, float thickness, glm::vec3 col);
    void addCylinder(std::vector<float> &v, glm::vec3 base, float r0, float r1, float h, int segs, glm::vec3 col);
    void addSeaweed(std::vector<float> &v, glm::vec3 base, float h, glm::vec3 col);
    void uploadMesh(Mesh &m, const std::vector<float> &v);
    void drawMesh(GLint modelLoc, const Mesh &m, const glm::mat4 &mat);
};
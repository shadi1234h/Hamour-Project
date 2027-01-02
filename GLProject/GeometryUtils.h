#pragma once

#include <vector>
#include <glm/glm.hpp>

namespace GeometryUtils {

// addTri
// بتضيف رؤوس مثلث مع لون واحد بتنسيق موقع ولون لكل رأس.
inline void addTri(std::vector<float>& v, const glm::vec3& a, const glm::vec3& b,
                   const glm::vec3& c, const glm::vec3& col) {
    v.insert(v.end(), {
        a.x, a.y, a.z, col.x, col.y, col.z,
        b.x, b.y, b.z, col.x, col.y, col.z,
        c.x, c.y, c.z, col.x, col.y, col.z
    });
}

// addQuad
// بتقسم الرباعي لمثلثين وبتضيفهم بنفس اللون.
inline void addQuad(std::vector<float>& v, const glm::vec3& a, const glm::vec3& b,
                    const glm::vec3& c, const glm::vec3& d, const glm::vec3& col) {
    addTri(v, a, b, c, col);
    addTri(v, a, c, d, col);
}

}

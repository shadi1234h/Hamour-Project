#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in float aAlpha;

// model, view, perspective
// إذا عدّلنا هالمصفوفات بيتغيّر مكان أشعة الشمس وميلها على الشاشة.
uniform mat4 model, view, perspective;
out float vAlpha;

void main() {
    vAlpha = aAlpha;
    gl_Position = perspective * view * model * vec4(aPos, 1.0);
}

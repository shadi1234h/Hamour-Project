#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 vertexColor;

// model, view, perspective
// إذا عدّلنا هالمصفوفات بيتغيّر مكان المجسم وطريقة عرضه على الكاميرا.
uniform mat4 model, view, perspective;
out vec3 color;
out vec3 worldPos;
out float dist;

void main() {
    color = vertexColor;
    vec4 wp = model * vec4(pos, 1.0);
    worldPos = wp.xyz;
    vec4 viewPos = view * wp;
    dist = length(viewPos.xyz);
    gl_Position = perspective * viewPos;
}

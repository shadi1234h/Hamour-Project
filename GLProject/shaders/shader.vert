#version 330 core
layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 vertexColor;

uniform mat4 model, view, perspective;
uniform float time;

out vec3 color;
out float dist;

void main() {
    color = vertexColor;

    // حساب موقع النقطة بالنسبة للكاميرا لاستخراج المسافة
    vec4 viewPos = view * model * vec4(pos, 1.0);
    dist = length(viewPos.xyz);

    gl_Position = perspective * viewPos;
}
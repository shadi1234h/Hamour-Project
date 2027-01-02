#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 view, perspective;
// time
// إذا عدّلنا الزمن أو سرعة الارتفاع بيتغيّر مسار الفقاعات وسرعة طلوعها.
uniform float time;
void main() {
    vec3 p = aPos;
    // bubbleTravel
    // إذا عدّلنا هالقيم بيتغيّر طول دورة الفقاعة ومقدار تمايلها الجانبي.
    p.y = mod(p.y + time * 2.5, 45.0);
    p.x += sin(time * 1.5 + aPos.z) * 0.6;
    gl_Position = perspective * view * vec4(p, 1.0);
    gl_PointSize = 6.5;
}

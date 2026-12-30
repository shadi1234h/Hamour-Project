#version 330 core
in vec3 color;
in float dist;

uniform float time;
out vec4 FragColor;

void main() {
    // لون ضباب أعماق البحر (نفس لون الخلفية)
    vec3 fogColor = vec3(0.02, 0.12, 0.25);

    // خففت كثافة الضباب شوي مشان تبين الجبال والرمال بوضوح من بعيد
    float fogFactor = clamp(exp(-0.012 * dist), 0.0, 1.0);

    // دمج لون القاع مع لون الماء
    vec3 finalColor = mix(fogColor, color, fogFactor);

    FragColor = vec4(finalColor, 1.0);
}
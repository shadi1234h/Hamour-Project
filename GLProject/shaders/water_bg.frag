#version 330 core
// RIPPLE_SPEED
// إذا زدنا السرعة بتتحرك التموجات أسرع على سطح البحر.
const float RIPPLE_SPEED = 1.0;
// SPARKLE_STRENGTH
// إذا زدنا القيمة بتقوى لمعة الضوء قرب أعلى الشاشة.
const float SPARKLE_STRENGTH = 0.16;
in vec2 uv;
// time
// إذا عدّلنا الزمن أو سرعته بيتغيّر توقيت حركة تموّجات سطح البحر.
uniform float time;
out vec4 FragColor;

void main() {
    // center
    // إذا عدّلنا المركز بيتغيّر مكان اللمعة الفاتحة بالخلفية.
    vec2 center = vec2(0.48, 0.92);
    vec2 d = (uv - center) * vec2(0.95, 1.35);
    float dist = length(d);

    float ripple1 = sin(uv.x * 22.0 + time * RIPPLE_SPEED * 1.1) * cos(uv.y * 30.0 - time * RIPPLE_SPEED * 0.7);
    float ripple2 = cos(uv.x * 35.0 - time * RIPPLE_SPEED * 0.9) * sin(uv.y * 18.0 + time * RIPPLE_SPEED * 0.8);
    // surfaceMask
    // إذا عدّلنا هالحدود بيتغيّر ارتفاع المنطقة اللي بتظهر فيها لمعة السطح.
    float surfaceMask = smoothstep(0.74, 0.99, uv.y);
    float waveEnergy = clamp((ripple1 + ripple2) * 0.5 + 0.5, 0.0, 1.0);
    float surfaceSparkle = pow(waveEnergy, 5.0) * surfaceMask * SPARKLE_STRENGTH;

    vec3 deepAbyss   = vec3(0.043, 0.169, 0.275);
    vec3 midOcean    = vec3(0.110, 0.431, 0.549);
    vec3 surfaceGlow = vec3(0.294, 0.765, 0.835);

    float glow = 1.0 - smoothstep(0.0, 1.05, dist);
    float depthBlend = smoothstep(0.02, 0.92, uv.y);
    vec3 col = mix(deepAbyss, midOcean, depthBlend);
    col = mix(col, surfaceGlow, glow * 0.60);
    col += vec3(0.58, 0.91, 1.0) * surfaceSparkle;

    FragColor = vec4(col, 1.0);
}

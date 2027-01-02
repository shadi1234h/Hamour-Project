#version 330 core
// RAY_INTENSITY
// إذا زدنا القيمة بتصير الأشعة أوضح، وإذا خفّضناها بتصير أشفّ.
const float RAY_INTENSITY = 0.20;
// RAY_SHIMMER_SPEED
// إذا عدّلنا السرعة بيتغيّر إيقاع وميض الأشعة.
const float RAY_SHIMMER_SPEED = 0.85;
in float vAlpha;
// time, rayPhase
// إذا عدّلنا الزمن أو فرق الطور بيتغيّر توقيت لمعان كل شعاع.
uniform float time;
uniform float rayPhase;
out vec4 FragColor;

void main() {
    float shimmer = 0.5 + 0.5 * sin(time * RAY_SHIMMER_SPEED + rayPhase);
    float softFade = smoothstep(0.0, 1.0, clamp(vAlpha, 0.0, 1.0));
    vec3 cyan = vec3(0.28, 0.78, 0.88);
    vec3 rayColor = mix(cyan, vec3(0.88, 0.98, 1.0), 0.10 + shimmer * 0.22);
    float rayAlpha = pow(softFade, 1.15) * RAY_INTENSITY * (0.72 + shimmer * 0.28);
    FragColor = vec4(rayColor, rayAlpha);
}

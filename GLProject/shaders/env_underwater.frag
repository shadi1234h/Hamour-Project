#version 330 core
// CAUSTICS_STRENGTH
// إذا زدنا القيمة بتقوى بقع الضوء، وإذا خفّضناها بتصير أهدى.
const float CAUSTICS_STRENGTH = 0.42;
// CAUSTICS_SPEED
// إذا عدّلنا السرعة بيتغيّر إيقاع حركة تموّجات الضوء.
const float CAUSTICS_SPEED = 1.0;
// FOG_DENSITY
// إذا زدنا الكثافة بتختفي الأجسام البعيدة أسرع بالضباب.
const float FOG_DENSITY = 0.0056;
// RED_ABSORPTION
// إذا زدناها بيمتص الماء الأحمر أسرع وبيميل اللون للأزرق.
const float RED_ABSORPTION = 0.0042;
in vec3 color;
in vec3 worldPos;
in float dist;

// time, alpha, interiorLight
// إذا عدّلنا هالقيم بيتغيّر تحريك الماء وشفافية المجسمات وإضاءة البيوت من جوّا.
uniform float time;
uniform float alpha = 1.0;
uniform float interiorLight = 0.0;
out vec4 FragColor;

void main() {
    vec3 dx = dFdx(worldPos);
    vec3 dy = dFdy(worldPos);
    vec3 rawNormal = cross(dx, dy);
    float nLen = length(rawNormal);
    vec3 normal = (nLen > 0.0001) ? (rawNormal / nLen) : vec3(0.0, 1.0, 0.0);

    vec3 lightDir = normalize(vec3(0.18, 1.0, 0.25));
    float diff = max(dot(normal, lightDir), 0.48);

    if (interiorLight > 0.5) {
        vec3 warm = color * vec3(1.35, 1.22, 1.02);
        FragColor = vec4(clamp(warm, 0.0, 1.0), alpha);
        return;
    }

    // dualLayerCaustics
    // إذا عدّلنا تردد الطبقتين أو حدّ الارتفاع بيتغيّر شكل اللمعان على الأسطح.
    float caustics = 0.0;
    if (worldPos.y < 3.5) {
        float layerA = sin(worldPos.x * 0.24 + time * CAUSTICS_SPEED)
                     * cos(worldPos.z * 0.21 - time * CAUSTICS_SPEED * 0.83);
        float layerB = cos((worldPos.x + worldPos.z) * 0.17 + time * CAUSTICS_SPEED * 1.27)
                     * sin((worldPos.x - worldPos.z) * 0.13 - time * CAUSTICS_SPEED * 0.71);
        float interference = abs(layerA * 0.62 + layerB * 0.38);
        caustics = smoothstep(0.48, 0.88, interference) * CAUSTICS_STRENGTH;
    }

    // channelAbsorption
    // إذا عدّلنا المعاملات بيتغيّر تلاشي الأحمر والأخضر والأزرق مع المسافة.
    vec3 absorption = vec3(RED_ABSORPTION, RED_ABSORPTION * 0.40, RED_ABSORPTION * 0.22);
    vec3 underwaterColor = color * exp(-dist * absorption);

    vec3 waterTint = vec3(0.110, 0.431, 0.549);
    float tintStrength = clamp(dist * 0.0032, 0.06, 0.42);
    vec3 litColor = mix(underwaterColor, waterTint, tintStrength) * (diff + caustics);

    float heightFactor = clamp((worldPos.y + 4.0) / 45.0, 0.0, 1.0);
    vec3 abyssBlue   = vec3(0.043, 0.169, 0.275);
    vec3 midOcean    = vec3(0.110, 0.431, 0.549);
    vec3 surfaceGlow = vec3(0.294, 0.765, 0.835);

    vec3 fogColor = mix(abyssBlue, midOcean, smoothstep(0.0, 0.55, heightFactor));
    fogColor = mix(fogColor, surfaceGlow, smoothstep(0.50, 1.0, heightFactor));

    // fogFactor
    // إذا عدّلنا الكثافة بيتغيّر مدى ظهور الأجسام البعيدة وسط الضباب.
    float fogFactor = clamp(exp(-FOG_DENSITY * dist), 0.0, 1.0);
    FragColor = vec4(mix(fogColor, litColor, fogFactor), alpha);
}

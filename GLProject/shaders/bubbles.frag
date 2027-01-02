#version 330 core
out vec4 FragColor;
void main() {
    vec2 c = gl_PointCoord - vec2(0.5);
    float d = length(c);
    // bubbleRadius
    // إذا عدّلنا الحد بيتغيّر حجم الفقاعة الظاهر قبل قصّ أطرافها.
    if (d > 0.5) discard;
    // bubbleRim
    // إذا عدّلنا المجال بيتغيّر عرض وقوة الحافة السماوية حول الفقاعة.
    float rim = smoothstep(0.34, 0.47, d) * (1.0 - smoothstep(0.47, 0.5, d));
    // specularHighlight
    // إذا عدّلنا المركز أو الحجم بيتغيّر مكان ولمعة النقطة البيضاء.
    float highlight = 1.0 - smoothstep(0.035, 0.085, length(c - vec2(-0.16, -0.16)));
    vec3 bubbleColor = mix(vec3(0.30, 0.84, 0.96), vec3(0.96, 1.0, 1.0), highlight);
    float bubbleAlpha = clamp(0.20 + rim * 0.48 + highlight * 0.50, 0.0, 0.92);
    FragColor = vec4(bubbleColor, bubbleAlpha);
}

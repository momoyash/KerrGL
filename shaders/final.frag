#version 330 core
in  vec2 vUV;
out vec4 FragColor;

uniform sampler2D sceneTex;
uniform sampler2D bloomTex;
uniform float bloomStrength;
uniform float exposure;

// ACES Filmic tonemap (Narkowicz fit)
vec3 aces(vec3 x) {
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec3 scene = texture(sceneTex, vUV).rgb;
    vec3 bloom = texture(bloomTex, vUV).rgb;

    vec3 hdr = scene + bloom * bloomStrength;
    hdr *= exposure;

    vec3 mapped = aces(hdr);
    // gamma 2.2
    mapped = pow(mapped, vec3(1.0 / 2.2));
    FragColor = vec4(mapped, 1.0);
}

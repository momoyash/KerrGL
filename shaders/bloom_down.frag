#version 330 core
// 13-tap COD-style downsample. From "Next Generation Post Processing in Call
// of Duty Advanced Warfare", Jorge Jimenez 2014.
in  vec2 vUV;
out vec4 FragColor;

uniform sampler2D srcTex;
uniform vec2  srcTexel;     // 1.0 / srcSize
uniform int   firstPass;    // 1 = apply Karis average to limit fireflies

vec3 sample_at(vec2 uv) { return texture(srcTex, uv).rgb; }

float karis(vec3 c) {
    float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
    return 1.0 / (1.0 + l);
}

void main() {
    vec2 t = srcTexel;

    vec3 a = sample_at(vUV + t * vec2(-2.0,  2.0));
    vec3 b = sample_at(vUV + t * vec2( 0.0,  2.0));
    vec3 c = sample_at(vUV + t * vec2( 2.0,  2.0));
    vec3 d = sample_at(vUV + t * vec2(-2.0,  0.0));
    vec3 e = sample_at(vUV);
    vec3 f = sample_at(vUV + t * vec2( 2.0,  0.0));
    vec3 g = sample_at(vUV + t * vec2(-2.0, -2.0));
    vec3 h = sample_at(vUV + t * vec2( 0.0, -2.0));
    vec3 i = sample_at(vUV + t * vec2( 2.0, -2.0));

    vec3 j = sample_at(vUV + t * vec2(-1.0,  1.0));
    vec3 k = sample_at(vUV + t * vec2( 1.0,  1.0));
    vec3 l = sample_at(vUV + t * vec2(-1.0, -1.0));
    vec3 m = sample_at(vUV + t * vec2( 1.0, -1.0));

    vec3 result;
    if (firstPass == 1) {
        // Partial Karis averaging over the four 2x2 boxes to suppress fireflies
        vec3 g0 = (a + b + d + e) * 0.25;
        vec3 g1 = (b + c + e + f) * 0.25;
        vec3 g2 = (d + e + g + h) * 0.25;
        vec3 g3 = (e + f + h + i) * 0.25;
        vec3 g4 = (j + k + l + m) * 0.25;
        float w0 = karis(g0), w1 = karis(g1), w2 = karis(g2),
              w3 = karis(g3), w4 = karis(g4);
        float wsum = w0 + w1 + w2 + w3 + w4;
        result = (g0*w0 + g1*w1 + g2*w2 + g3*w3 + g4*w4) / max(wsum, 1e-5);
    } else {
        result =  e * 0.125
               + (a + c + g + i) * 0.03125
               + (b + d + f + h) * 0.0625
               + (j + k + l + m) * 0.125;
    }
    FragColor = vec4(max(result, 0.0), 1.0);
}

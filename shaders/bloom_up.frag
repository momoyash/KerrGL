#version 330 core
// 3x3 tent upsample. Used additively over the previous (larger) mip.
in  vec2 vUV;
out vec4 FragColor;

uniform sampler2D srcTex;
uniform vec2  srcTexel;
uniform float radius;

void main() {
    float r = radius;
    vec3 s =
        texture(srcTex, vUV + srcTexel * vec2(-1.0,  1.0) * r).rgb * 1.0
      + texture(srcTex, vUV + srcTexel * vec2( 0.0,  1.0) * r).rgb * 2.0
      + texture(srcTex, vUV + srcTexel * vec2( 1.0,  1.0) * r).rgb * 1.0
      + texture(srcTex, vUV + srcTexel * vec2(-1.0,  0.0) * r).rgb * 2.0
      + texture(srcTex, vUV).rgb                                   * 4.0
      + texture(srcTex, vUV + srcTexel * vec2( 1.0,  0.0) * r).rgb * 2.0
      + texture(srcTex, vUV + srcTexel * vec2(-1.0, -1.0) * r).rgb * 1.0
      + texture(srcTex, vUV + srcTexel * vec2( 0.0, -1.0) * r).rgb * 2.0
      + texture(srcTex, vUV + srcTexel * vec2( 1.0, -1.0) * r).rgb * 1.0;
    FragColor = vec4(s / 16.0, 1.0);
}

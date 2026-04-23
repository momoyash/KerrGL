#version 330 core
in  float warpDepth;
out vec4  FragColor;

void main() {
    // warpDepth < 0 near BH (deep well), ~0 at grid edge (flat space)
    // Max depth is ~7.5e10 m for SagA* with a 25-cell grid at 1e10 spacing
    float depth = clamp(-warpDepth / 7.5e10, 0.0, 1.0);

    // Blue for flat space, orange-red for strongly curved regions
    vec3 flat_col = vec3(0.20, 0.50, 0.85);
    vec3 warp_col = vec3(0.95, 0.48, 0.08);
    vec3 lineColor = mix(flat_col, warp_col, depth * depth);

    // Lines become brighter and more opaque closer to the BH
    float alpha = mix(0.20, 0.80, depth);
    FragColor = vec4(lineColor, alpha);
}

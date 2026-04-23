#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 viewProj;
out float warpDepth;

void main() {
    gl_Position = viewProj * vec4(aPos, 1.0);
    warpDepth = aPos.y;
}

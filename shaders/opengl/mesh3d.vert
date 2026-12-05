#version 330 core
layout(location = 0) in vec3 cetusPosition;
layout(location = 1) in vec4 cetusColor;
layout(location = 2) in vec2 cetusUv;
out vec4 vColor;
out vec2 vUv;
void main() {
    gl_Position = vec4(cetusPosition, 1.0);
    vColor = cetusColor;
    vUv = cetusUv;
}

#version 330 core
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D source;
void main() {
    vec4 c = texture(source, vUv);
    fragColor = vec4(1.0 - c.rgb, c.a);
}

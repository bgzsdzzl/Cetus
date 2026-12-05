#version 330 core
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D source;
void main() {
    vec4 c = texture(source, vUv);
    vec3 mapped = c.rgb / (c.rgb + vec3(1.0));
    mapped = pow(mapped, vec3(1.0 / 2.2));
    fragColor = vec4(clamp(mapped, 0.0, 1.0), c.a);
}

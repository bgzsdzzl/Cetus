#version 330 core
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D source;
void main() {
    vec4 c = texture(source, vUv);
    float l = dot(c.rgb, vec3(0.2126, 0.7152, 0.0722));
    fragColor = vec4(l, l, l, c.a);
}

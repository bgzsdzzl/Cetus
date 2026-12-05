#version 330 core
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D source;
void main() {
    vec4 c = texture(source, vUv);
    vec3 s = vec3(
        dot(c.rgb, vec3(0.393, 0.769, 0.189)),
        dot(c.rgb, vec3(0.349, 0.686, 0.168)),
        dot(c.rgb, vec3(0.272, 0.534, 0.131)));
    fragColor = vec4(clamp(s, 0.0, 1.0), c.a);
}

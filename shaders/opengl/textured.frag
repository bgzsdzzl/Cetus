#version 330 core
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D atlas;
void main() {
    if (vUv.x < 0.0001 && vUv.y < 0.0001) { fragColor = vColor; return; }
    float dist = texture(atlas, vUv).a;
    float w = max(fwidth(dist) * 0.5, 0.002);
    float coverage = smoothstep(0.5 - w, 0.5 + w, dist);
    fragColor = vec4(vColor.rgb, vColor.a * coverage);
}

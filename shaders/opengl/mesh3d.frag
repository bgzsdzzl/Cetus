#version 330 core
in vec4 vColor;
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D atlas;
void main() {
    if (vUv.x < 0.0001 && vUv.y < 0.0001) { fragColor = vColor; return; }
    fragColor = vec4(vColor.rgb, vColor.a * texture(atlas, vUv).a);
}

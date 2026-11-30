#version 330 core

in vec2 vUV;
out vec4 fragColor;
uniform sampler2D uImage;
uniform int uFrame;
uniform int uAtlas;
uniform float uTime;

void main() {
    vec2 uv = vUV;
    if (uAtlas == 1) {
        vec2 cell = vec2(float(uFrame % 10), float(uFrame / 10));
        uv = (cell + vUV) / vec2(10.0, 4.0);
    }
    vec4 color = texture(uImage, uv);
    if (uAtlas == 1 && color.r > 0.9 && color.b > 0.9 && color.g < 0.2)
        discard;
    if (uAtlas == 1) {
        float glow = 0.92 + 0.08 * sin(uTime * 3.0);
        color.rgb *= vec3(1.0, glow, 1.0);
    }
    fragColor = color;
}

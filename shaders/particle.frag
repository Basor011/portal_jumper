#version 330 core

out vec4 fragColor;
uniform vec3 uColor;

void main() {
    float distance = length(gl_PointCoord - vec2(0.5));
    float alpha = 1.0 - smoothstep(0.15, 0.5, distance);
    fragColor = vec4(uColor, alpha * 0.8);
}
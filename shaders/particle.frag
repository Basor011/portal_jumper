#version 330 core

out vec4 fragColor;
uniform vec3 uTint;
uniform int uShape;   // 0 circle, 1 square, 2 diamond

void main() {
    vec2 p = abs(gl_PointCoord - vec2(0.5));
    float distance = length(p);
    if (uShape == 1) distance = max(p.x, p.y);
    if (uShape == 2) distance = p.x + p.y; //manhattan
    float alpha = 1.0 - smoothstep(0.3, 0.5, distance);
    fragColor = vec4(mix(uTint, vec3(1.0), 0.5), alpha * 0.8);
}
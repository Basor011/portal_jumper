#version 330 core

in vec2 vUV;
out vec4 fragColor;
uniform float uAlpha;

float box(vec2 p, vec2 center, vec2 half_size) {
    vec2 d = abs(p - center) - half_size;
    return step(max(d.x, d.y), 0.0);
}

void main() {
    vec2 p = vUV * vec2(40.0, 24.0);   // glyph design units, y points down

    float plus = max(box(p, vec2(10.0, 12.0), vec2(7.0, 2.0)),
                     box(p, vec2(10.0, 12.0), vec2(2.0, 7.0)));
    float one = max(box(p, vec2(29.0, 12.0), vec2(2.0, 9.0)),      // stem
                    box(p, vec2(24.5, 6.0), vec2(2.5, 2.0)));      // flag

    fragColor = vec4(1.0, 0.9, 0.3, max(plus, one) * uAlpha);
}
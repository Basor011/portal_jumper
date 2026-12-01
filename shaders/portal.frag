#version 330 core

in vec2 vUV;
out vec4 fragColor;
uniform float uTime;
uniform vec3 uColor;

void main() {
    vec2 p = vUV * 2.0 - 1.0;               // centered coordinates, -1..1
    float radius = length(p);
    float angle = atan(p.y, p.x);           // -pi..pi

    // Four spiral arms that rotate over time.
    float spiral = 0.5 + 0.5 * sin(4.0 * angle + 9.0 * radius - 3.0 * uTime);

    float inside = 1.0 - smoothstep(0.80, 0.95, radius);     // soft circular edge
    float core = 1.0 - smoothstep(0.0, 0.45, radius);        // bright center
    float rim = smoothstep(0.65, 0.85, radius) * (1.0 - smoothstep(0.85, 0.95, radius));

    vec3 color = uColor * (0.35 + 0.65 * spiral) + vec3(core * 0.5) + uColor * rim * 0.8;
    fragColor = vec4(color, inside);
}
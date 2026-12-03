#version 330 core

in vec2 vUV;
out vec4 fragColor;
uniform sampler2D uImage;
uniform int uOutcome;
uniform bool uHasFood;
uniform vec2 uPlayerPosition;
uniform vec2 uFoodPosition;
uniform float uPickupGlow;
uniform sampler2D uOldImage;
uniform float uTransition;   // 0 = just teleported, 1 = finished


vec4 transition_color() {
    vec2 offset = vUV - uPlayerPosition;
    float star = 0.75 + 0.25 * cos(8.0 * atan(offset.y, offset.x));   // 8 points
    float reach = uTransition * 3.0 * star;                           // star radius
    float inside = 1.0 - smoothstep(reach - 0.03, reach, length(offset));

    vec4 color = mix(texture(uOldImage, vUV), texture(uImage, vUV), inside);
    color.rgb += vec3(1.0, 0.8, 1.0) * inside * (1.0 - inside) * 2.0;   // glowing edge
    return color;
}



vec3 color_left_of_closest_food(vec3 color) {
    if (!uHasFood) return color;

    vec2 direction = uFoodPosition - uPlayerPosition;
    vec2 relative = vUV - uPlayerPosition;

    float side = direction.x * relative.y - direction.y * relative.x;

    if (side > 0.0) {
        color = mix(color, vec3(1.0, 0.3, 0.7), 0.4);
    }
    return color;
}

vec3 pickup_glow(vec3 color) {
    float distance = length(vUV - uPlayerPosition);
    float radius = mix(0.22, 0.04, uPickupGlow);
    float ring = 1.0 - smoothstep(0.005, 0.03, abs(distance - radius));
    float glow = ring * uPickupGlow;
    return mix(color, vec3(1.0, 0.85, 0.25), 0.85 * glow);
}

void main() {
    vec4 color = transition_color();
    float distance_to_center = 1.3 * length(vUV - vec2(0.5));
    float shade = 1.0 - 0.3 * smoothstep(0.25, 0.72, distance_to_center);
    vec3 rgb = color.rgb * shade;
    rgb = color_left_of_closest_food(rgb);
    if (uOutcome < 0) rgb = mix(rgb, vec3(0.75, 0.08, 0.10), 0.35);
    if (uOutcome > 0) rgb = mix(rgb, vec3(0.10, 0.65, 0.25), 0.25);
    rgb = pickup_glow(rgb);
    fragColor = vec4(rgb, color.a);
}

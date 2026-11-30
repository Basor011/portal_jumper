#version 330 core

in vec2 vUV;
out vec4 fragColor;
uniform vec2 uCamera;
uniform sampler2D uRoom;
uniform ivec2 uRoomSize;

bool is_wall(ivec2 cell) {
    if (cell.x < 0 || cell.y < 0 || cell.x >= uRoomSize.x || cell.y >= uRoomSize.y)
    return true;
    return texelFetch(uRoom, cell, 0).r == 0.0;
}

void main() {
    vec2 world = vec2(vUV.x, 1.0 - vUV.y) * 512.0 + uCamera;
    ivec2 cell = ivec2(floor(world / 64.0));

    float alternate = float((cell.x + cell.y) % 2);
    vec3 floor_color = mix(vec3(0.13, 0.20, 0.27), vec3(0.15, 0.23, 0.30), alternate);
    vec3 wall_color = vec3(0.42, 0.45, 0.55);
    vec3 base = is_wall(cell) ? wall_color : floor_color;

    float line = 1.0 - step(1.0, min(mod(world.x, 64.0), mod(world.y, 64.0)));
    fragColor = vec4(base + line * 0.05, 1.0);
}
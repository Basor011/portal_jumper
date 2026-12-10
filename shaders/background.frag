#version 330 core

in vec2 vUV;
out vec4 fragColor;
uniform vec2 uCamera;
uniform sampler2D uRoom;
uniform ivec2 uRoomSize;
uniform vec3 uFloorColor;
uniform vec3 uWallColor;

bool is_wall(ivec2 cell) {
    if (cell.x < 0 || cell.y < 0 || cell.x >= uRoomSize.x || cell.y >= uRoomSize.y) // AKO JE VAN SOBE
    return true;
    return texelFetch(uRoom, cell, 0).r == 0.0; //red channel 0.0 = wall
}

void main() {
    vec2 world = vec2(vUV.x, 1.0 - vUV.y) * 512.0 + uCamera;
    ivec2 cell = ivec2(floor(world / 64.0));

    float alternate = float((cell.x + cell.y) % 2);
    vec3 floor_color = mix(uFloorColor, uFloorColor * 1.15, alternate); // malo svetlije za preglednost
    vec3 base = is_wall(cell) ? uWallColor : floor_color;

    float line = 1.0 - step(1.0, min(mod(world.x, 64.0), mod(world.y, 64.0)));
    fragColor = vec4(base + line * 0.05, 1.0);
}
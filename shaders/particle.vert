#version 330 core

layout (location = 0) in vec2 aPosition;   // 0..1, y up
layout (location = 1) in float aSize;
uniform vec2 uCamera;                      // camera position / view_size

void main() {
    // Bigger particles are "closer", so the camera moves them more.
    vec2 shift = vec2(uCamera.x, -uCamera.y) * aSize * 0.15;
    vec2 position = fract(aPosition - shift);
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
    gl_PointSize = aSize;
}
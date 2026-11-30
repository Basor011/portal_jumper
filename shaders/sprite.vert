#version 330 core

layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aUV;
out vec2 vUV;
uniform vec2 uWorld;
uniform vec2 uCamera;
uniform vec2 uSize;

void main() {
    vec2 local = (aPosition + 1.0) * 0.5 * uSize;
    vec2 screen = uWorld - uCamera + local;
    vec2 ndc = vec2(screen.x / 256.0 - 1.0, 1.0 - screen.y / 256.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUV = aUV;
}

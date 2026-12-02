#version 410 core

out vec2 screenPosition;

const vec2 corners[3] = vec2[3](
    vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0)
);

void main() {
    screenPosition = corners[gl_VertexID];
    gl_Position = vec4(screenPosition, 0.0, 1.0);
}

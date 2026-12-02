#version 410 core

uniform vec2 scale;
uniform vec2 center;
out vec2 uv;

void main() {
    vec2 corner = vec2(gl_VertexID % 2, gl_VertexID / 2);
    gl_Position = vec4((corner * 2.0 - 1.0) * scale + center, 0.0, 1.0);
    uv = vec2(corner.x, 1.0 - corner.y);
}

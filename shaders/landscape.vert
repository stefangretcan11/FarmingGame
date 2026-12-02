#version 410 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoords;

uniform mat4 view;
uniform mat4 projection;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 uv;

void main() {
    worldPosition = position;
    worldNormal = normal;
    uv = texCoords;
    gl_Position = projection * view * vec4(position, 1.0);
}

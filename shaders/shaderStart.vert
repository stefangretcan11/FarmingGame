#version 410 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 sunLightSpace;
uniform mat4 penLampLightSpace;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 uv;
out vec4 positionInSunSpace;
out vec4 positionInPenLampSpace;

void main() {
    vec4 world = model * vec4(position, 1.0);
    worldPosition = world.xyz;
    worldNormal = transpose(inverse(mat3(model))) * normal;
    uv = texCoords;
    positionInSunSpace = sunLightSpace * world;
    positionInPenLampSpace = penLampLightSpace * world;
    gl_Position = projection * view * world;
}

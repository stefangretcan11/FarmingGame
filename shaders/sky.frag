#version 410 core

in vec2 screenPosition;
uniform mat4 inverseProjection;
uniform mat3 viewToWorld;
uniform vec3 horizonColor;

out vec4 color;

void main() {
    vec3 viewRay = (inverseProjection * vec4(screenPosition, 1.0, 1.0)).xyz;
    vec3 skyDirection = normalize(viewToWorld * viewRay);
    float elevation = smoothstep(0.0, 0.62, skyDirection.y);
    color = vec4(mix(horizonColor, vec3(0.085, 0.275, 0.55), elevation), 1.0);
}

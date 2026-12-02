#version 410 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;

uniform sampler2D diffuseTexture;
uniform vec3 cameraPosition;
uniform vec3 sunDirection;
uniform vec3 horizonColor;

out vec4 color;

void main() {
    vec3 normal = normalize(worldNormal);
    float daylight = max(dot(normal, sunDirection), 0.0);
    vec3 ground = texture(diffuseTexture, uv).rgb * (0.46 + 0.48 * daylight);
    float haze = smoothstep(25.0, 98.0, distance(cameraPosition.xz, worldPosition.xz));
    color = vec4(mix(ground, horizonColor, haze), 1.0);
}

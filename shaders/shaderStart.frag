#version 410 core

struct PointLight {
    vec3 position;
    vec3 intensity;
    float range;
};

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;
in vec4 positionInSunSpace;
in vec4 positionInPenLampSpace;

uniform sampler2D diffuseTexture;
uniform sampler2D sunShadowMap;
uniform sampler2D penLampShadowMap;
uniform float penLampCutoff;
uniform vec3 sunDirection;
uniform vec3 materialEmission;
uniform PointLight outdoorLamps[3];
uniform PointLight barnLamps[3];
uniform ivec3 outdoorLampsEnabled;
uniform ivec3 barnLampsEnabled;

out vec4 color;

// Compare one stored depth with the fragment depth, as in lab9.
float shadowVisibility(sampler2D depthMap, vec4 lightSpacePosition,
                       vec3 normal, vec3 lightDirection) {
    if (lightSpacePosition.w <= 0.0) {
        return 1.0;
    }

    vec3 coords = lightSpacePosition.xyz / lightSpacePosition.w * 0.5 + 0.5;
    if (any(lessThan(coords, vec3(0.0))) || any(greaterThan(coords, vec3(1.0)))) {
        return 1.0;
    }

    float alignment = max(dot(normal, lightDirection), 0.0);
    float bias = max(0.002 * (1.0 - alignment), 0.0005);
    float closestDepth = texture(depthMap, coords.xy).r;
    return coords.z - bias > closestDepth ? 0.0 : 1.0;
}

vec3 pointContribution(PointLight light, vec3 normal) {
    vec3 offset = light.position - worldPosition;
    float distance = length(offset);
    float diffuse = max(dot(normal, offset / max(distance, 0.001)), 0.0);
    float falloff = 1.0 - smoothstep(light.range * 0.6, light.range, distance);
    float attenuation = falloff / (1.0 + 0.22 * distance + 0.20 * distance * distance);
    return light.intensity * diffuse * attenuation;
}

void main() {
    vec3 normal = normalize(worldNormal);
    if (!gl_FrontFacing) {
        normal = -normal;
    }

    // Keep the indoor pendants on the interior side of the barn walls.
    bool insideBarn = worldPosition.x > 3.0 && worldPosition.x < 8.29
                   && worldPosition.z < -2.20 && worldPosition.z > -6.31
                   && worldPosition.y < 3.05;
    float interiorWeight = insideBarn ? smoothstep(2.20, 2.45, -worldPosition.z) : 0.0;
    // Outdoor ambient light keeps shaded walls and ground readable.
    vec3 ambient = mix(vec3(0.28, 0.30, 0.35), vec3(0.11, 0.11, 0.13), interiorWeight);
    float sunlight = max(dot(normal, sunDirection), 0.0)
                   * shadowVisibility(sunShadowMap, positionInSunSpace, normal, sunDirection);
    vec3 light = ambient + sunlight * vec3(0.65, 0.52, 0.41);
    for (int i = 0; i < 3; ++i) {
        if (outdoorLampsEnabled[i] != 0) {
            light += pointContribution(outdoorLamps[i], normal);
        }
    }
    if (insideBarn && barnLampsEnabled[0] != 0) {
        PointLight penLamp = barnLamps[0];
        vec3 offset = penLamp.position - worldPosition;
        vec3 towardLamp = offset / max(length(offset), 0.001);
        float cone = smoothstep(penLampCutoff, penLampCutoff + 0.12, towardLamp.y);
        float visibility = shadowVisibility(penLampShadowMap, positionInPenLampSpace,
                                            normal, towardLamp);
        light += interiorWeight * pointContribution(penLamp, normal) * cone * visibility;
    }

    // The other pendants provide fill light in the shaded areas.
    if (insideBarn) {
        for (int i = 1; i < 3; ++i) {
            if (barnLampsEnabled[i] != 0) {
                light += interiorWeight * pointContribution(barnLamps[i], normal);
            }
        }
    }

    // Bulb meshes share emissive materials. Their positions identify the fixture.
    vec3 emission = materialEmission;
    if (any(greaterThan(emission, vec3(0.0)))) {
        for (int i = 0; i < 3; ++i) {
            bool outdoorBulbOff = outdoorLampsEnabled[i] == 0
                               && distance(worldPosition, outdoorLamps[i].position) < 0.34;
            bool barnBulbOff = barnLampsEnabled[i] == 0
                            && distance(worldPosition, barnLamps[i].position) < 0.34;
            if (outdoorBulbOff || barnBulbOff) {
                emission = vec3(0.0);
            }
        }
    }
    color = vec4(texture(diffuseTexture, uv).rgb * light + emission * 0.55, 1.0);
}

#include "Collision.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace farm {
namespace {
    constexpr float playerRadius = 0.20f;

    struct Rectangle {
        glm::vec2 min;
        glm::vec2 max;
    };

    struct Fence {
        glm::vec2 start;
        glm::vec2 end;
    };

    // Collision coordinates are in the same XZ plane as the farm model.
    const std::array obstacles = {
        Rectangle{{-8.04f,-6.29f},{-2.86f,-2.41f}}, // House
        Rectangle{{-8.28f, 2.71f},{-5.58f, 4.55f}}, // Coop

        Rectangle{{ 2.90f,-6.43f},{ 3.06f,-2.12f}}, // Barn left wall
        Rectangle{{ 8.22f,-6.43f},{ 8.38f,-2.12f}}, // Barn right wall
        Rectangle{{ 2.90f,-6.43f},{ 8.38f,-6.25f}}, // Barn back wall
        Rectangle{{ 2.90f,-2.23f},{ 4.55f,-1.99f}}, // Front, left of the doors
        Rectangle{{ 6.73f,-2.23f},{ 8.38f,-1.99f}}, // Front, right of the doors

        Rectangle{{ 3.25f, 1.66f},{ 4.85f, 4.88f}}, // Garden beds
        Rectangle{{ 5.07f, 1.66f},{ 6.67f, 4.88f}},
        Rectangle{{ 6.89f, 1.66f},{ 8.49f, 4.88f}},
        Rectangle{{ 1.21f, 0.53f},{ 1.73f, 0.99f}}, // Pump
        Rectangle{{ 2.06f, 0.485f},{ 2.44f, 1.335f}}, // Trough
        Rectangle{{ 2.24f, 0.29f},{ 2.40f, 0.45f}}, // Lamp post

        Rectangle{{ 4.755f,-3.875f},{ 5.205f,-3.505f}}, // Egg stands
        Rectangle{{ 6.035f,-4.815f},{ 6.485f,-4.445f}},
        Rectangle{{ 5.035f,-5.885f},{ 5.485f,-5.515f}},

        Rectangle{{-9.36f,-4.40f},{-8.88f,-3.92f}}, // Tree trunks
        Rectangle{{-9.08f,-7.16f},{-8.64f,-6.72f}},
        Rectangle{{-2.16f,-6.95f},{-1.64f,-6.43f}},
        Rectangle{{ 1.02f,-7.34f},{ 1.46f,-6.90f}},
        Rectangle{{10.10f,-6.57f},{10.60f,-6.07f}},
        Rectangle{{ 8.93f, 1.34f},{ 9.33f, 1.74f}},

        Rectangle{{-3.91f,-2.60f},{-3.29f,-1.98f}}, // Crates and firewood
        Rectangle{{-8.18f, 4.06f},{-7.62f, 4.62f}},
        Rectangle{{ 8.21f,-3.36f},{ 9.81f,-2.46f}},
        Rectangle{{ 8.55f,-4.95f},{ 9.60f,-4.20f}},

        Rectangle{{ -4.81f,-11.11f},{ -4.49f,-10.79f}}, // Orchard trunks
        Rectangle{{ -5.11f,-13.84f},{ -4.79f,-13.52f}},
        Rectangle{{ -2.06f,-13.64f},{ -1.74f,-13.32f}},
        Rectangle{{  3.69f,-11.94f},{  4.01f,-11.62f}},
        Rectangle{{  6.00f,-14.01f},{  6.32f,-13.69f}},
        Rectangle{{ -6.96f,-12.41f},{ -6.24f,-11.83f}}, // Apple crates
        Rectangle{{  3.82f,-10.52f},{  4.54f, -9.94f}},
        Rectangle{{  4.58f,-10.67f},{  5.30f,-10.09f}},
        Rectangle{{ -1.755f,-10.83f},{-.985f,-10.19f}}, // Basket stand
    };

    const std::array fences = {
        Fence{{-10.65f,-7.90f},{ -1.43f,-7.90f}}, // Farm perimeter
        Fence{{  1.43f,-7.90f},{ 10.65f,-7.90f}},
        Fence{{-10.65f,-7.90f},{-10.65f, 6.80f}},
        Fence{{ 10.65f,-7.90f},{ 10.65f, 5.90f}},
        Fence{{-10.65f, 6.80f},{ -5.80f, 7.10f}},
        Fence{{  5.20f, 7.10f},{ 10.65f, 5.90f}},

        Fence{{ -9.35f, 2.10f},{ -9.35f, 5.35f}}, // Coop enclosure
        Fence{{ -9.35f, 5.35f},{ -7.12f, 5.35f}},
        Fence{{ -9.35f, 2.10f},{ -8.15f, 2.10f}},

        Fence{{  3.28f,-3.22f},{  4.70f,-3.22f}}, // Barn pens
        Fence{{  4.70f,-3.22f},{  4.70f,-6.08f}},
        Fence{{  6.56f,-3.22f},{  8.00f,-3.22f}},
        Fence{{  6.56f,-3.22f},{  6.56f,-6.08f}},

        Fence{{ -1.43f, -7.91f},{ -1.43f, -8.91f}}, // Open orchard gate
        Fence{{  1.43f, -7.91f},{  1.43f, -8.91f}},
        Fence{{ -8.40f, -9.25f},{ -8.40f,-15.42f}}, // Orchard perimeter
        Fence{{  8.40f, -9.25f},{  8.40f,-15.42f}},
        Fence{{ -8.40f,-15.42f},{  8.40f,-15.42f}},
    };

    bool overlapsRectangle(glm::vec2 position, const Rectangle& box) {
        const glm::vec2 closest = glm::clamp(position, box.min, box.max);
        const glm::vec2 offset = position - closest;
        return glm::dot(offset, offset) < playerRadius * playerRadius;
    }

    bool overlapsFence(glm::vec2 position, const Fence& fence) {
        const glm::vec2 line = fence.end - fence.start;
        const float fraction = glm::clamp(
            glm::dot(position - fence.start, line) / glm::dot(line, line), 0.f, 1.f);
        const glm::vec2 offset = position - (fence.start + line * fraction);
        constexpr float reach = playerRadius + 0.08f;
        return glm::dot(offset, offset) < reach * reach;
    }

    glm::vec2 doorLocalPosition(glm::vec2 position, glm::vec3 hinge, float angle) {
        const glm::vec2 relative = position - glm::vec2(hinge.x, hinge.z);
        const float cosine = std::cos(glm::radians(angle));
        const float sine = std::sin(glm::radians(angle));
        return {relative.x * cosine - relative.y * sine,
                relative.x * sine + relative.y * cosine};
    }

    bool blocked(glm::vec2 position, float doorAngle) {
        // Beyond the old back edge, the ground is only as wide as the orchard.
        if (position.y < -8.95f && std::abs(position.x) > 8.56f) {
            return true;
        }
        for (const auto& obstacle : obstacles) {
            if (overlapsRectangle(position, obstacle)) {
                return true;
            }
        }
        for (const auto& fence : fences) {
            if (overlapsFence(position, fence)) {
                return true;
            }
        }
        return touchesBarnDoors(position, doorAngle);
    }
}

bool touchesBarnDoors(glm::vec2 position, float doorAngle) {
    // Test against each leaf in its original OBJ coordinates.
    const Rectangle leftLeaf{{0.009f,-0.055f},{1.104f,0.10f}};
    const Rectangle rightLeaf{{-1.104f,-0.055f},{-0.009f,0.10f}};
    return overlapsRectangle(doorLocalPosition(position, leftDoorHinge, doorAngle), leftLeaf)
        || overlapsRectangle(doorLocalPosition(position, rightDoorHinge, -doorAngle), rightLeaf);
}

glm::vec2 resolveMovement(glm::vec2 start, glm::vec2 target, float doorAngle) {
    // Short steps prevent tunneling. Independent axes let the player slide along walls.
    constexpr float maxStep = 0.16f;
    const glm::vec2 delta = target - start;
    const int steps = std::max(1, static_cast<int>(std::ceil(glm::length(delta) / maxStep)));
    const glm::vec2 step = delta / static_cast<float>(steps);
    for (int i = 0; i < steps; ++i) {
        const glm::vec2 nextX = start + glm::vec2(step.x, 0.f);
        if (!blocked(nextX, doorAngle)) {
            start.x = nextX.x;
        }
        const glm::vec2 nextZ = start + glm::vec2(0.f, step.y);
        if (!blocked(nextZ, doorAngle)) {
            start.y = nextZ.y;
        }
    }
    return start;
}
}

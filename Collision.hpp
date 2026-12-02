#ifndef Collision_hpp
#define Collision_hpp

#include <glm/glm.hpp>

namespace farm {
    inline const glm::vec3 leftDoorHinge(4.5165f, 0.17f, -2.0f);
    inline const glm::vec3 rightDoorHinge(6.7635f, 0.17f, -2.0f);

    bool touchesBarnDoors(glm::vec2 position, float doorAngle);
    glm::vec2 resolveMovement(glm::vec2 start, glm::vec2 target, float doorAngle);
}

#endif

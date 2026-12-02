#include "Camera.hpp"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/euler_angles.hpp>

namespace gps {

    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp)
        : cameraPosition(cameraPosition),
          cameraTarget(cameraTarget),
          worldUpDirection(glm::normalize(cameraUp)) {
        cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, worldUpDirection));
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));

        // Camera orientation uses local -Z as forward.
        const glm::mat4 orientation(
            glm::vec4(cameraRightDirection, 0.0f),
            glm::vec4(cameraUpDirection, 0.0f),
            glm::vec4(-cameraFrontDirection, 0.0f),
            glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
        float yawRadians, pitchRadians, rollRadians;
        glm::extractEulerAngleYXZ(orientation, yawRadians, pitchRadians, rollRadians);
        pitch = glm::degrees(pitchRadians);
        yaw = -glm::degrees(yawRadians);
    }

    //return the view matrix, using the glm::lookAt() function
    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    void Camera::setPosition(glm::vec3 position) {
        cameraPosition = position;
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        // Walking follows the ground plane even when the player looks up or down.
        const glm::vec3 forward = glm::normalize(
            cameraFrontDirection - glm::dot(cameraFrontDirection, worldUpDirection) * worldUpDirection);
        if (direction == MOVE_FORWARD) {
            cameraPosition += forward * speed;
        } else if (direction == MOVE_BACKWARD) {
            cameraPosition -= forward * speed;
        } else if (direction == MOVE_RIGHT) {
            cameraPosition += cameraRightDirection * speed;
        } else if (direction == MOVE_LEFT) {
            cameraPosition -= cameraRightDirection * speed;
        }
        cameraPosition.x = std::clamp(cameraPosition.x, -11.45f, 11.45f);
        cameraPosition.z = std::clamp(cameraPosition.z, -15.75f, 8.80f);
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float pitch, float yaw) {
        this->pitch = std::clamp(this->pitch + pitch, -89.0f, 89.0f);
        this->yaw += yaw;

        // Apply yaw around Y and pitch around local X; roll stays zero.
        glm::mat4 rotation = glm::rotate(
            glm::mat4(1.0f), glm::radians(-this->yaw), glm::vec3(0.0f, 1.0f, 0.0f));
        rotation = glm::rotate(
            rotation, glm::radians(this->pitch), glm::vec3(1.0f, 0.0f, 0.0f));
        cameraFrontDirection = glm::normalize(
            glm::vec3(rotation * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, worldUpDirection));
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
        cameraTarget = cameraPosition + cameraFrontDirection;
    }
}

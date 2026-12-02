#include "Shader.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

#include "Camera.hpp"
#include "Collision.hpp"
#include "Hud.hpp"
#include "Model3D.hpp"
#include "Scenery.hpp"

namespace {
    const std::string assetDir = FARM_ASSET_DIR;
    constexpr float cameraSpeed = 3.5f;
    constexpr float standingEyeHeight = 1.66f;
    constexpr float crouchingEyeHeight = 1.0f;
    constexpr float crouchTransitionSpeed = 3.0f;
    constexpr float mouseSensitivity = 0.10f;

    gps::Camera camera(
        glm::vec3(0.65f, standingEyeHeight, 7.85f),
        glm::vec3(0.0f, 1.2f, -2.0f),
        glm::vec3(0.0f, 1.0f, 0.0f));
    double previousMouseX, previousMouseY;
    glm::ivec3 outdoorLampsEnabled(1);
    glm::ivec3 barnLampsEnabled(1);
    bool crouching = false;
    bool doorsOpen = false;
    float doorAngle = 0.f;

    constexpr float maxDoorAngle = 88.f;
    constexpr float doorSpeed = 155.f;

    struct Egg {
        glm::vec3 position;
        bool collected = false;
    };

    std::array eggs = {
        Egg{{4.98f, 0.655f, -3.69f}},
        Egg{{6.26f, 0.655f, -4.63f}},
        Egg{{5.26f, 0.655f, -5.70f}},
    };
    std::size_t eggsCollected = 0;
    bool eggsDelivered = false;
    const glm::vec2 basketPosition(-1.37f, -10.51f);

    void tryMove(gps::MOVE_DIRECTION direction, float distance) {
        const glm::vec3 start = camera.getPosition();
        camera.move(direction, distance);
        const glm::vec3 target = camera.getPosition();
        const glm::vec2 position = farm::resolveMovement(
            {start.x, start.z}, {target.x, target.z}, doorAngle);
        camera.setPosition({position.x, start.y, position.y});
    }

    constexpr int shadowMapSize = 2048;
    constexpr float barnLampHalfAngle = 48.0f;
    // A higher sun keeps the building shadows close to their walls.
    const glm::vec3 sunDirection = glm::normalize(glm::vec3(-0.58f, 1.14f, 0.46f));

    struct PointLight {
        glm::vec3 position;
        glm::vec3 intensity;
        float range;
    };

    // Positions are in OBJ coordinates: X right, Y up, Z toward the entrance.
    const std::array outdoorLamps = {
        PointLight{{-6.96f, 1.785f, 4.72f}, {1.70f, 0.88f, 0.38f}, 4.3f}, // Coop
        PointLight{{ 2.32f, 2.375f, 0.70f}, {1.80f, 0.95f, 0.43f}, 4.5f}, // Pump
        PointLight{{ 5.66f, 2.725f,-1.92f}, {1.90f, 1.00f, 0.48f}, 4.0f}, // Barn entrance
    };
    const std::array barnLamps = {
        PointLight{{ 4.02f, 2.14f,-4.08f}, {2.35f, 1.40f, 0.67f}, 3.2f}, // Left pen
        PointLight{{ 7.25f, 2.14f,-4.08f}, {2.35f, 1.40f, 0.67f}, 3.2f}, // Right pen
        PointLight{{ 5.64f, 2.13f,-5.75f}, {1.90f, 1.13f, 0.54f}, 3.0f}, // Aisle
    };

    enum class Interaction { None, Doors, BarnSwitch, OutdoorLamp, BarnLamp, Egg, Basket };

    struct InteractionTarget {
        Interaction type = Interaction::None;
        std::size_t index = 0;
    };

    InteractionTarget nearbyInteraction() {
        const glm::vec3 position = camera.getPosition();
        const glm::vec2 onGround(position.x, position.z);
        InteractionTarget closest;
        float closestDistance = std::numeric_limits<float>::max();
        const auto consider = [&](Interaction type, std::size_t index,
                                  glm::vec2 location, float reach) {
            const glm::vec2 offset = onGround - location;
            const float distance = glm::dot(offset, offset);
            if (distance <= reach * reach && distance < closestDistance) {
                closest = {type, index};
                closestDistance = distance;
            }
        };

        consider(Interaction::Doors, 0, {5.64f, -2.0f}, 1.70f);
        consider(Interaction::BarnSwitch, 0, {6.86f, -2.035f}, 1.10f);

        for (std::size_t i = 0; i < outdoorLamps.size(); ++i) {
            const glm::vec3 lamp = outdoorLamps[i].position;
            // The entrance lantern has its own switch on the left jamb.
            const glm::vec2 control = i == 2 ? glm::vec2(4.38f, -1.92f)
                                             : glm::vec2(lamp.x, lamp.z);
            consider(Interaction::OutdoorLamp, i, control, 0.95f);
        }
        // The barn lights can be reached from the aisle beside the pens.
        const std::array barnControls = {
            glm::vec2(5.00f, -4.08f),
            glm::vec2(6.28f, -4.08f),
            glm::vec2(5.90f, -5.75f),
        };
        for (std::size_t i = 0; i < barnControls.size(); ++i) {
            consider(Interaction::BarnLamp, i, barnControls[i], 0.85f);
        }
        for (std::size_t i = 0; i < eggs.size(); ++i) {
            const Egg& egg = eggs[i];
            if (!egg.collected) {
                consider(Interaction::Egg, i, {egg.position.x, egg.position.z}, 0.72f);
            }
        }
        if (eggsCollected == eggs.size() && !eggsDelivered) {
            consider(Interaction::Basket, 0, basketPosition, 1.15f);
        }
        return closest;
    }

    bool anyBarnLampsOn() {
        return glm::any(glm::notEqual(barnLampsEnabled, glm::ivec3(0)));
    }

    void toggleBarnLamps() {
        barnLampsEnabled = glm::ivec3(anyBarnLampsOn() ? 0 : 1);
    }

    Prompt nearbyPrompt() {
        const InteractionTarget target = nearbyInteraction();
        switch (target.type) {
        case Interaction::Doors:
            return doorsOpen ? Prompt::CloseDoors : Prompt::OpenDoors;
        case Interaction::BarnSwitch:
            return anyBarnLampsOn() ? Prompt::TurnOffLamps : Prompt::TurnOnLamps;
        case Interaction::OutdoorLamp:
            return outdoorLampsEnabled[target.index] ? Prompt::TurnOffLamp : Prompt::TurnOnLamp;
        case Interaction::BarnLamp:
            return barnLampsEnabled[target.index] ? Prompt::TurnOffLamp : Prompt::TurnOnLamp;
        case Interaction::Egg:
            return Prompt::CollectEgg;
        case Interaction::Basket:
            return Prompt::DeliverEggs;
        case Interaction::None:
            return Prompt::None;
        }
        return Prompt::None;
    }

    void setPointLights(GLuint program, const std::string& uniform,
                        const std::array<PointLight, 3>& lights) {
        for (std::size_t i = 0; i < lights.size(); ++i) {
            const auto& light = lights[i];
            const std::string element = uniform + "[" + std::to_string(i) + "]";
            glUniform3fv(glGetUniformLocation(program, (element + ".position").c_str()),
                         1, glm::value_ptr(light.position));
            glUniform3fv(glGetUniformLocation(program, (element + ".intensity").c_str()),
                         1, glm::value_ptr(light.intensity));
            glUniform1f(glGetUniformLocation(program, (element + ".range").c_str()),
                        light.range);
        }
    }

    void keyboardCallback(GLFWwindow* window, int key, int, int action, int) {
        if (action != GLFW_PRESS) {
            return;
        }
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        if (key == GLFW_KEY_C) {
            crouching = !crouching;
        }
        if (key == GLFW_KEY_L) {
            toggleBarnLamps();
        }
        if (key == GLFW_KEY_E) {
            const InteractionTarget target = nearbyInteraction();
            switch (target.type) {
            case Interaction::Doors:
                doorsOpen = !doorsOpen;
                break;
            case Interaction::BarnSwitch:
                toggleBarnLamps();
                break;
            case Interaction::OutdoorLamp:
                outdoorLampsEnabled[target.index] = !outdoorLampsEnabled[target.index];
                break;
            case Interaction::BarnLamp:
                barnLampsEnabled[target.index] = !barnLampsEnabled[target.index];
                break;
            case Interaction::Egg:
                eggs[target.index].collected = true;
                ++eggsCollected;
                break;
            case Interaction::Basket:
                eggsDelivered = true;
                break;
            case Interaction::None:
                break;
            }
        }
    }

    void mouseCallback(GLFWwindow*, double x, double y) {
        const float yaw = static_cast<float>(x - previousMouseX) * mouseSensitivity;
        const float pitch = static_cast<float>(previousMouseY - y) * mouseSensitivity;
        previousMouseX = x;
        previousMouseY = y;
        camera.rotate(pitch, yaw);
    }

    void updateEyeHeight(float deltaTime) {
        glm::vec3 position = camera.getPosition();
        const float target = crouching ? crouchingEyeHeight : standingEyeHeight;
        const float maxStep = crouchTransitionSpeed * deltaTime;
        position.y += std::clamp(target - position.y, -maxStep, maxStep);
        camera.setPosition(position);
    }

    void processMovement(GLFWwindow* window, float deltaTime) {
        const int forward = glfwGetKey(window, GLFW_KEY_W) - glfwGetKey(window, GLFW_KEY_S);
        const int right = glfwGetKey(window, GLFW_KEY_D) - glfwGetKey(window, GLFW_KEY_A);
        const float distance = cameraSpeed * deltaTime;
        const float step = forward && right ? distance / std::sqrt(2.0f) : distance;

        if (forward != 0) {
            tryMove(forward > 0 ? gps::MOVE_FORWARD : gps::MOVE_BACKWARD, step);
        }
        if (right != 0) {
            tryMove(right > 0 ? gps::MOVE_RIGHT : gps::MOVE_LEFT, step);
        }
    }

    GLFWwindow* initOpenGLWindow() {
        glfwSetErrorCallback([](int, const char* message) {
            std::cerr << "GLFW: " << message << '\n';
        });
        if (!glfwInit()) {
            return nullptr;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
        glfwWindowHint(GLFW_SAMPLES, 4);
        GLFWwindow* window = glfwCreateWindow(1152, 720, "FermaProiectPG", nullptr, nullptr);
        if (!window) {
            glfwTerminate();
            return nullptr;
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        glfwGetCursorPos(window, &previousMouseX, &previousMouseY);
        glfwSetCursorPosCallback(window, mouseCallback);
        glfwSetKeyCallback(window, keyboardCallback);
        return window;
    }

    struct ShadowMap {
        GLuint framebuffer = 0;
        GLuint texture = 0;

        ~ShadowMap() {
            glDeleteFramebuffers(1, &framebuffer);
            glDeleteTextures(1, &texture);
        }
    };

    struct SceneModels {
        gps::Model3D farm;
        gps::Model3D orchard;
        gps::Model3D leftDoor;
        gps::Model3D rightDoor;
        gps::Model3D nests;
        gps::Model3D entranceSwitch;
        gps::Model3D egg;
    };

    void drawScene(gps::Shader& shader, SceneModels& models) {
        shader.useShaderProgram();
        const GLint modelLocation = glGetUniformLocation(shader.shaderProgram, "model");
        const glm::mat4 identity(1.f);
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(identity));
        models.farm.Draw(shader);
        models.orchard.Draw(shader);
        models.nests.Draw(shader);
        models.entranceSwitch.Draw(shader);

        const glm::vec3 axis(0.f, 1.f, 0.f);
        const glm::mat4 leftModel = glm::rotate(glm::translate(identity, farm::leftDoorHinge),
                                               glm::radians(doorAngle), axis);
        const glm::mat4 rightModel = glm::rotate(glm::translate(identity, farm::rightDoorHinge),
                                                glm::radians(-doorAngle), axis);
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(leftModel));
        models.leftDoor.Draw(shader);
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(rightModel));
        models.rightDoor.Draw(shader);

        for (const auto& egg : eggs) {
            if (egg.collected) {
                continue;
            }
            const glm::mat4 eggModel = glm::translate(identity, egg.position);
            glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(eggModel));
            models.egg.Draw(shader);
        }

        if (eggsDelivered) {
            const std::array offsets = {
                glm::vec2(-.087f, .047f), glm::vec2(.085f, .037f), glm::vec2(0.f, -.083f),
            };
            for (const auto offset : offsets) {
                const glm::vec3 position(basketPosition.x + offset.x, .775f,
                                         basketPosition.y + offset.y);
                const glm::mat4 eggModel = glm::scale(glm::translate(identity, position),
                                                     glm::vec3(.69f));
                glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(eggModel));
                models.egg.Draw(shader);
            }
        }
    }

    bool initShadowMap(ShadowMap& shadowMap) {
        glGenTextures(1, &shadowMap.texture);
        glBindTexture(GL_TEXTURE_2D, shadowMap.texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowMapSize, shadowMapSize,
                     0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const GLfloat border[] = {1.f, 1.f, 1.f, 1.f};
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

        glGenFramebuffers(1, &shadowMap.framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowMap.framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                               shadowMap.texture, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return complete;
    }

    void renderShadowMap(const ShadowMap& shadowMap, const glm::mat4& lightSpaceMatrix,
                         gps::Shader& depthShader, SceneModels& models) {
        glBindFramebuffer(GL_FRAMEBUFFER, shadowMap.framebuffer);
        glViewport(0, 0, shadowMapSize, shadowMapSize);
        glClear(GL_DEPTH_BUFFER_BIT);
        depthShader.useShaderProgram();
        glUniformMatrix4fv(glGetUniformLocation(depthShader.shaderProgram, "lightSpaceMatrix"),
                           1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        drawScene(depthShader, models);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    int renderScene(GLFWwindow* window) {
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_FRAMEBUFFER_SRGB);
        Scenery scenery;
        if (!scenery.load(assetDir, sunDirection)) {
            return 1;
        }

        Hud hud;
        if (!hud.load(assetDir)) {
            return 1;
        }

        gps::Shader shader;
        shader.loadShader(assetDir + "/shaders/shaderStart.vert",
                          assetDir + "/shaders/shaderStart.frag");
        GLint linked = GL_FALSE;
        glGetProgramiv(shader.shaderProgram, GL_LINK_STATUS, &linked);
        if (!linked) {
            glDeleteProgram(shader.shaderProgram);
            return 1;
        }

        SceneModels models;
        const std::string objectDir = assetDir + "/objects/farm/";
        models.farm.LoadModel(objectDir + "Farm.obj");
        models.orchard.LoadModel(assetDir + "/objects/orchard/Orchard.obj");
        models.leftDoor.LoadModel(objectDir + "BarnDoorLeft.obj");
        models.rightDoor.LoadModel(objectDir + "BarnDoorRight.obj");
        models.nests.LoadModel(objectDir + "EggNests.obj");
        models.egg.LoadModel(objectDir + "Egg.obj");
        models.entranceSwitch.LoadModel(objectDir + "EntranceLampSwitch.obj");

        const glm::vec3 sunTarget(0.f, 0.f, -3.f);
        const glm::mat4 sunView = glm::lookAt(
            sunTarget + sunDirection * 23.f, sunTarget, glm::vec3(0.f, 1.f, 0.f));
        const glm::mat4 sunLightSpace =
            glm::ortho(-17.5f, 17.5f, -16.f, 16.f, 2.f, 45.f) * sunView;

        // The lamp above the left pen points down. Its cone fits in one 2D depth map.
        const PointLight& penLamp = barnLamps.front();
        const glm::mat4 penLampView = glm::lookAt(
            penLamp.position, penLamp.position + glm::vec3(0.f, -1.f, 0.f),
            glm::vec3(0.f, 0.f, -1.f));
        const glm::mat4 penLampLightSpace = glm::perspective(
            glm::radians(2.f * barnLampHalfAngle), 1.f, 0.18f, penLamp.range) * penLampView;

        gps::Shader depthShader;
        depthShader.loadShader(assetDir + "/shaders/depthMap.vert",
                               assetDir + "/shaders/depthMap.frag");
        glGetProgramiv(depthShader.shaderProgram, GL_LINK_STATUS, &linked);
        ShadowMap sunShadowMap;
        ShadowMap penLampShadowMap;
        if (!linked || !initShadowMap(sunShadowMap) || !initShadowMap(penLampShadowMap)) {
            std::cerr << "Could not initialize the shadow maps.\n";
            glDeleteProgram(depthShader.shaderProgram);
            glDeleteProgram(shader.shaderProgram);
            return 1;
        }

        shader.useShaderProgram();
        glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "sunLightSpace"),
                           1, GL_FALSE, glm::value_ptr(sunLightSpace));
        glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "penLampLightSpace"),
                           1, GL_FALSE, glm::value_ptr(penLampLightSpace));
        glUniform1f(glGetUniformLocation(shader.shaderProgram, "penLampCutoff"),
                    std::cos(glm::radians(barnLampHalfAngle)));
        glUniform3fv(glGetUniformLocation(shader.shaderProgram, "sunDirection"),
                     1, glm::value_ptr(sunDirection));
        setPointLights(shader.shaderProgram, "outdoorLamps", outdoorLamps);
        setPointLights(shader.shaderProgram, "barnLamps", barnLamps);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, sunShadowMap.texture);
        glUniform1i(glGetUniformLocation(shader.shaderProgram, "sunShadowMap"), 4);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, penLampShadowMap.texture);
        glUniform1i(glGetUniformLocation(shader.shaderProgram, "penLampShadowMap"), 5);
        const GLint outdoorLampsLoc = glGetUniformLocation(shader.shaderProgram, "outdoorLampsEnabled");
        const GLint barnLampsLoc = glGetUniformLocation(shader.shaderProgram, "barnLampsEnabled");
        const GLint viewLoc = glGetUniformLocation(shader.shaderProgram, "view");
        const GLint projectionLoc = glGetUniformLocation(shader.shaderProgram, "projection");
        bool shadowsDirty = true;
        std::size_t shadowEggCount = eggsCollected;
        bool shadowEggsDelivered = eggsDelivered;
        double lastFrame = glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            const double now = glfwGetTime();
            const float deltaTime = std::min(static_cast<float>(now - lastFrame), 0.05f);
            lastFrame = now;
            const float previousAngle = doorAngle;
            const float rotation = deltaTime * doorSpeed;
            const float nextAngle = std::clamp(doorAngle + (doorsOpen ? rotation : -rotation),
                                                0.f, maxDoorAngle);
            const glm::vec3 player = camera.getPosition();
            if (!farm::touchesBarnDoors({player.x, player.z}, nextAngle)) {
                doorAngle = nextAngle;
            }
            shadowsDirty = shadowsDirty || previousAngle != doorAngle;
            updateEyeHeight(deltaTime);
            processMovement(window, deltaTime);

            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            if (width == 0 || height == 0) {
                glfwWaitEvents();
                continue;
            }

            // Refresh the depth maps when the doors or eggs change position.
            if (shadowsDirty || shadowEggCount != eggsCollected || shadowEggsDelivered != eggsDelivered) {
                renderShadowMap(sunShadowMap, sunLightSpace, depthShader, models);
                renderShadowMap(penLampShadowMap, penLampLightSpace, depthShader, models);
                shadowsDirty = false;
                shadowEggCount = eggsCollected;
                shadowEggsDelivered = eggsDelivered;
            }

            glViewport(0, 0, width, height);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            const glm::mat4 projection = glm::perspective(
                glm::radians(65.0f), static_cast<float>(width) / height, 0.05f, 160.0f);
            const glm::mat4 view = camera.getViewMatrix();
            scenery.draw(view, projection, camera.getPosition());

            shader.useShaderProgram();
            glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
            glUniform3iv(outdoorLampsLoc, 1, glm::value_ptr(outdoorLampsEnabled));
            glUniform3iv(barnLampsLoc, 1, glm::value_ptr(barnLampsEnabled));
            drawScene(shader, models);
            hud.draw(nearbyPrompt(), eggsCollected, eggsDelivered, width, height);
            glfwSwapBuffers(window);
        }

        glDeleteProgram(depthShader.shaderProgram);
        glDeleteProgram(shader.shaderProgram);
        return 0;
    }
}

int main() {
    GLFWwindow* window = initOpenGLWindow();
    if (!window) {
        return 1;
    }

    const int result = renderScene(window);
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}

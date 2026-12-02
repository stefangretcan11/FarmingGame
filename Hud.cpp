#include "Hud.hpp"
#include "stb_image.h"

#include <algorithm>
#include <iostream>

bool Hud::load(const std::string& assetDirectory) {
    shader.loadShader(assetDirectory + "/shaders/hud.vert", assetDirectory + "/shaders/hud.frag");
    GLint linked = GL_FALSE;
    glGetProgramiv(shader.shaderProgram, GL_LINK_STATUS, &linked);
    if (!linked) {
        return false;
    }

    const std::array files = {
        "OpenDoors.png", "CloseDoors.png", "TurnOnLamps.png", "TurnOffLamps.png",
        "CollectEgg.png", "TurnOnLamp.png", "TurnOffLamp.png", "DeliverEggs.png",
        "Eggs0.png", "Eggs1.png", "Eggs2.png", "Eggs3.png",
        "BringEggsToBasket.png", "EggsDelivered.png"
    };
    glGenTextures(static_cast<GLsizei>(textures.size()), textures.data());
    for (std::size_t i = 0; i < files.size(); ++i) {
        const std::string path = assetDirectory + "/objects/hud/" + files[i];
        int width, height, channels;
        unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
        if (!pixels) {
            std::cerr << "Could not load HUD image: " << path << '\n';
            return false;
        }
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width, height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        stbi_image_free(pixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glGenVertexArrays(1, &vertexArray);
    shader.useShaderProgram();
    scaleLocation = glGetUniformLocation(shader.shaderProgram, "scale");
    centerLocation = glGetUniformLocation(shader.shaderProgram, "center");
    glUniform1i(glGetUniformLocation(shader.shaderProgram, "promptTexture"), 0);
    return true;
}

void Hud::drawImage(GLuint texture, float centerX, float centerY, float scaleX, float scaleY) {
    glUniform2f(centerLocation, centerX, centerY);
    glUniform2f(scaleLocation, scaleX, scaleY);
    glBindTexture(GL_TEXTURE_2D, texture);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Hud::draw(Prompt prompt, std::size_t eggsCollected, bool eggsDelivered, int width, int height) {
    constexpr float promptAspect = 512.f / 76.f;
    constexpr float counterAspect = 180.f / 62.f;
    const float promptHeight = std::min(height * 0.095f, width * 0.86f / promptAspect);
    const float counterHeight = std::min(height * 0.080f, width * 0.43f / counterAspect);
    const float counterScaleX = counterHeight * counterAspect / width;
    const float counterScaleY = counterHeight / height;
    const float margin = std::min(width, height) * 0.032f;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader.useShaderProgram();
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vertexArray);

    drawImage(textures[promptCount + eggsCollected],
              -1.f + 2.f * margin / width + counterScaleX,
              1.f - 2.f * margin / height - counterScaleY, counterScaleX, counterScaleY);
    if (eggsCollected == counterFrameCount - 1) {
        const std::size_t status = promptCount + counterFrameCount + (eggsDelivered ? 1 : 0);
        drawImage(textures[status], 0.f, 0.50f,
                  promptHeight * promptAspect / width, promptHeight / height);
    }
    if (prompt != Prompt::None) {
        drawImage(textures[static_cast<std::size_t>(prompt)], 0.f, -0.75f,
                  promptHeight * promptAspect / width, promptHeight / height);
    }

    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

Hud::~Hud() {
    glDeleteTextures(static_cast<GLsizei>(textures.size()), textures.data());
    glDeleteVertexArrays(1, &vertexArray);
    glDeleteProgram(shader.shaderProgram);
}

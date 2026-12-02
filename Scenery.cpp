#include "Scenery.hpp"

#include <glm/gtc/type_ptr.hpp>

namespace {
    bool isLinked(const gps::Shader& shader) {
        GLint linked = GL_FALSE;
        glGetProgramiv(shader.shaderProgram, GL_LINK_STATUS, &linked);
        return linked == GL_TRUE;
    }
}

bool Scenery::load(const std::string& assetDirectory, glm::vec3 sunDirection) {
    const std::string shaders = assetDirectory + "/shaders/";
    skyShader.loadShader(shaders + "sky.vert", shaders + "sky.frag");
    landscapeShader.loadShader(shaders + "landscape.vert", shaders + "landscape.frag");
    if (!isLinked(skyShader) || !isLinked(landscapeShader)) {
        return false;
    }

    glGenVertexArrays(1, &skyVertexArray);
    landscape.LoadModel(assetDirectory + "/objects/landscape/Landscape.obj");

    // The distant hills blend into the same color used at the sky's horizon.
    const glm::vec3 horizonColor(0.53f, 0.73f, 0.85f);
    skyShader.useShaderProgram();
    glUniform3fv(glGetUniformLocation(skyShader.shaderProgram, "horizonColor"),
                 1, glm::value_ptr(horizonColor));

    landscapeShader.useShaderProgram();
    glUniform3fv(glGetUniformLocation(landscapeShader.shaderProgram, "horizonColor"),
                 1, glm::value_ptr(horizonColor));
    glUniform3fv(glGetUniformLocation(landscapeShader.shaderProgram, "sunDirection"),
                 1, glm::value_ptr(sunDirection));
    return true;
}

void Scenery::draw(const glm::mat4& view, const glm::mat4& projection, glm::vec3 cameraPosition) {
    glDisable(GL_DEPTH_TEST);
    skyShader.useShaderProgram();
    const glm::mat4 inverseProjection = glm::inverse(projection);
    const glm::mat3 viewToWorld = glm::transpose(glm::mat3(view));
    glUniformMatrix4fv(glGetUniformLocation(skyShader.shaderProgram, "inverseProjection"),
                       1, GL_FALSE, glm::value_ptr(inverseProjection));
    glUniformMatrix3fv(glGetUniformLocation(skyShader.shaderProgram, "viewToWorld"),
                       1, GL_FALSE, glm::value_ptr(viewToWorld));
    glBindVertexArray(skyVertexArray);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);

    landscapeShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(landscapeShader.shaderProgram, "view"),
                       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(landscapeShader.shaderProgram, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(landscapeShader.shaderProgram, "cameraPosition"),
                 1, glm::value_ptr(cameraPosition));
    landscape.Draw(landscapeShader);
}

Scenery::~Scenery() {
    glDeleteVertexArrays(1, &skyVertexArray);
    glDeleteProgram(skyShader.shaderProgram);
    glDeleteProgram(landscapeShader.shaderProgram);
}

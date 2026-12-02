#ifndef Scenery_hpp
#define Scenery_hpp

#include "Model3D.hpp"
#include "Shader.hpp"

#include <glm/glm.hpp>
#include <string>

class Scenery {
public:
    bool load(const std::string& assetDirectory, glm::vec3 sunDirection);
    void draw(const glm::mat4& view, const glm::mat4& projection, glm::vec3 cameraPosition);
    ~Scenery();

private:
    gps::Shader skyShader{};
    gps::Shader landscapeShader{};
    gps::Model3D landscape;
    GLuint skyVertexArray = 0;
};

#endif

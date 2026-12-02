#ifndef Hud_hpp
#define Hud_hpp

#include "Shader.hpp"

#include <array>
#include <string>

enum class Prompt { OpenDoors, CloseDoors, TurnOnLamps, TurnOffLamps, CollectEgg, TurnOnLamp, TurnOffLamp, DeliverEggs, None };

class Hud {
public:
    bool load(const std::string& assetDirectory);
    void draw(Prompt prompt, std::size_t eggsCollected, bool eggsDelivered, int width, int height);
    ~Hud();

private:
    void drawImage(GLuint texture, float centerX, float centerY, float scaleX, float scaleY);

    gps::Shader shader{};
    static constexpr std::size_t promptCount = static_cast<std::size_t>(Prompt::None);
    static constexpr std::size_t counterFrameCount = 4;
    std::array<GLuint, promptCount + counterFrameCount + 2> textures{};
    GLuint vertexArray = 0;
    GLint scaleLocation = -1;
    GLint centerLocation = -1;
};

#endif

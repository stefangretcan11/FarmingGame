#version 410 core

in vec2 uv;
uniform sampler2D promptTexture;
out vec4 color;

void main() {
    color = texture(promptTexture, uv);
}

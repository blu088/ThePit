#version 330 core
in vec4 tint;
in vec2 texCoord;
uniform sampler2D atlas;
out vec4 result;
void main() {
    result = vec4(tint.rgb, tint.a * texture(atlas, texCoord).r);
}

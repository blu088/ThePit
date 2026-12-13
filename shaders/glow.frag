#version 330 core
in vec3 tint;
in vec2 texCoord;
out vec4 result;

void main() {
    float r = length(texCoord * 2. - 1.);
    float soft = pow(max(1. - r, 0.), 1.9);
    result = vec4(tint, soft * .22);
}

#version 330 core
layout(location=0) in vec3 position;
layout(location=2) in vec2 uv;
layout(location=3) in vec3 color;
out vec4 tint;
out vec2 texCoord;
void main() {
    gl_Position = vec4(position.xy, 0., 1.);
    tint = vec4(color, position.z);
    texCoord = uv;
}

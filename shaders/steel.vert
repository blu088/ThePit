#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=3) in vec3 color;
layout(location=5) in mat4 model;
layout(location=9) in vec4 crop;
flat out vec4 steelCrop;
uniform mat4 viewProjection;
out vec3 point, facing, tint;
out vec2 texCoord;
void main() {
    vec4 p = model * vec4(position, 1);
    point = p.xyz;
    facing = transpose(inverse(mat3(model))) * normal;
    tint = color;
    texCoord = uv;
    steelCrop = crop;
    gl_Position = viewProjection * p;
}

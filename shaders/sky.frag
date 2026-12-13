#version 330 core
in vec3 tint;
in vec2 texCoord;
out vec4 result;

void main() {
    vec3 horizon = mix(tint * .88, tint, smoothstep(0., 1., texCoord.y));
    result = vec4(horizon * 3.8, 1.);
}

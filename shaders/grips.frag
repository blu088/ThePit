#version 330 core
in vec2 uv;
out vec4 result;
uniform sampler2D sceneDepth;
uniform vec4 grips[2];
uniform mat4 inverseProjection;

vec3 viewPosition(vec2 screenUV, float linearDepth) {
    vec3 ray = (inverseProjection * vec4(screenUV * 2. - 1., -1., 1.)).xyz;
    return ray * (linearDepth / -ray.z);
}

void main() {
    float depth = viewDepth(texture(sceneDepth, uv).r);
    vec3 point = viewPosition(uv, depth);
    const float gripRadius = .15;
    float coverage = 0.;
    for (int i = 0; i < 2; ++i) {
        if (grips[i].w == 0.) continue;
        float radial = distance(point, grips[i].xyz);
        float width = 1.3 * clamp(fwidth(radial), .001, .012);
        float line = 1. - smoothstep(0., width, abs(radial - gripRadius));
        coverage = max(coverage, line * grips[i].w);
    }
    result = vec4(vec3(1.), coverage);
}

#version 330 core
out vec4 result;
uniform vec2 center;
uniform float opacity, stamina, trail, strikeAge, breath;

uniform float visibility;

void drawReticle() {
    vec2 offset = gl_FragCoord.xy - center;
    float radius = length(offset);
    if (breath > 0. && abs(radius - 16.) < .85) {
        float progress = 1. - abs(atan(offset.x, offset.y)) / 3.141593;
        if (progress <= breath) {
            result = vec4(vec3(1.), .5 + .5 * breath);
            return;
        }
    }
    if (abs(radius - 12.) < 1.25) {
        float turn = fract(atan(offset.x, offset.y) / 6.2831853 + 1.);
        if (turn >= stamina && turn < trail) {
            float white = 1. - .24 * smoothstep(.12, .52, strikeAge);
            result = vec4(vec3(white), 1.);
        } else {
            result = turn < stamina ? vec4(vec3(.78), .86)
                                    : vec4(vec3(.38), .65);
        }
        return;
    }

    vec2 p = abs(offset);
    float along = max(p.x, p.y), across = min(p.x, p.y);
    float ink = (1. - smoothstep(.35, 1., across))
              * smoothstep(2., 2.8, along) * (1. - smoothstep(5.5, 6.2, along));
    result = vec4(vec3(.9), ink * opacity);
}

void main() {
    drawReticle();
    result.rgb *= visibility;
}

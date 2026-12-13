#version 330 core
in vec2 uv;
out vec4 result;
uniform sampler2D sceneColor;
uniform float visibility;

void main() {
    vec3 radiance = texture(sceneColor, uv).rgb;
    vec3 mapped = radiance / (vec3(.88) + radiance);
    vec3 display = mix(12.92 * mapped, 1.055 * pow(mapped, vec3(1./2.4)) - .055,
                       step(vec3(.0031308), mapped));
    float dither = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))) - .5;
    result = vec4((display + dither / 255.) * visibility, 1.);
}

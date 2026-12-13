#version 330 core
uniform vec3 emission;

void main() {
    vec3 color = layerColor(albedo, texCoord, dFdx(texCoord), dFdy(texCoord));
    result = vec4(shade(color * tint, normalize(facing), emission, false), 1.);
}

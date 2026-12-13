uniform sampler2DShadow shadowMap;
uniform mat4 lightMatrix;
uniform vec3 sunDirection;
uniform vec4 aperture;

float sunlight(vec3 point, float bias) {
    float travel = (aperture.x - point.y) / sunDirection.y;
    vec3 opening = point + sunDirection * max(travel, 0.);
    float margin = min(aperture.w - abs(opening.x),
                       min(opening.z - aperture.y, aperture.z - opening.z));
    if (margin <= 0. || travel < 0.)
        return 0.;
    vec3 projected = (lightMatrix * vec4(point, 1.)).xyz * .5 + .5;
    if (any(lessThan(projected, vec3(0.))) || any(greaterThan(projected, vec3(1.))))
        return 0.;
    return smoothstep(0., .18, margin) *
           texture(shadowMap, vec3(projected.xy, projected.z - bias));
}

in vec3 point, facing, tint;
in vec2 texCoord;
out vec4 result;
uniform sampler2D albedo;
uniform int texels;
uniform vec3 eye;
uniform vec4 lamps[4];
uniform vec3 lampColors[4];

vec3 layerColor(sampler2D layer, vec2 uv, vec2 dx, vec2 dy) {
    if (texels <= 0)
        return textureGrad(layer, uv, dx, dy).rgb;
    float size = float(texels);
    float level = max(0., floor(log2(float(textureSize(layer,0).x) / size)));
    return textureLod(layer, (floor(uv * size) + .5) / size, level).rgb;
}

vec3 patchRandom(vec2 cell) {
    vec3 p = fract(cell.xyx * vec3(.1031, .1030, .0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.xxy + p.yxx) * p.zyx);
}

vec3 shade(vec3 stone, vec3 n, vec3 emission, bool metallic) {
    vec3 toEye = eye - point;
    float distanceToEye = length(toEye);
    float radius = 1. - smoothstep(2.5, 15.5, distanceToEye);
    float facingEye = max(dot(n, toEye / max(distanceToEye, .001)), 0.);
    float upperFace = max(n.y, 0.);
    float form = .60 + .26 * facingEye + .14 * upperFace;
    vec3 light = vec3(.012, .014, .017) +
                 vec3(.24, .24, .235) * radius * form;
    float shaftLight = 1. - smoothstep(6., 21., length(point.xz));
    light += vec3(.065, .078, .094) * shaftLight * (.65 + .35 * upperFace);
    float sun = sunlight(point, .00061);
    light += vec3(1.13,1.04,.94) * sun * max(dot(n,sunDirection),0.);
    for (int i = 0; i < 4; ++i) {
        vec3 d = lamps[i].xyz - point;
        float range = length(d);
        float falloff = max(1. - range / 3.85, 0.);
        float diffuse = .22 + .78 * max(dot(n, d / max(range, .001)), 0.);
        light += lampColors[i] * (falloff * falloff * diffuse * lamps[i].w);
    }
    if (metallic) {
        vec3 reflection = reflect(-normalize(toEye), n);
        light += vec3(.34,.37,.4) * radius * pow(max(0.,reflection.y), 5.);
    }
    float lowerVoid = smoothstep(-18., -1., point.y);
    vec3 shaded = stone * light * mix(.17, 1., lowerVoid) + emission * (.34 + stone * .42);
    return shaded;
}

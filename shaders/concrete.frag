#version 330 core
flat in vec2 halfSize;
uniform sampler2D mouldMap;

vec3 patches(sampler2D layer, vec2 uv, vec2 dx, vec2 dy, bool varyBrightness) {
    vec2 grid = uv / .28;
    vec2 f = fract(grid);
    vec2 blend = smoothstep(.29, .71, f);
    vec4 sum = vec4(0.);
    for (int i = 0; i < 4; ++i) {
        vec2 corner = vec2(i & 1, i >> 1);
        vec2 weight = mix(1. - blend, blend, corner);
        vec3 r = patchRandom(floor(grid) + corner);
        vec2 axis = r.z < .5 ? vec2(1,0) : vec2(0,1);
        if (fract(r.z * 2.) < .5) axis = -axis;
        mat2 rot = mat2(axis, vec2(-axis.y, axis.x));
        vec2 sampleUV = vec2(.5, .74) + (r.xy - .5) * vec2(.54, .08)
                      + rot * ((f - corner) * .28);
        vec3 color = layerColor(layer, sampleUV, rot * dx, rot * dy);
        float variation = varyBrightness ? .83 + .34 * r.x : 1.;
        float coverage = weight.x * weight.y * (.6 + 3. * color.g);
        sum += vec4(color * variation, 1.) * coverage;
    }
    return sum.rgb / sum.a;
}

vec3 projectStone(sampler2D layer, vec3 p, vec3 w, bool varyBrightness) {
    vec3 dx = dFdx(p), dy = dFdy(p);
    vec3 color = vec3(0.);
    if (w.x > 0.) color += w.x * patches(layer, p.zy, dx.zy, dy.zy, varyBrightness);
    if (w.y > 0.) color += w.y * patches(layer, p.xz, dx.xz, dy.xz, varyBrightness);
    if (w.z > 0.) color += w.z * patches(layer, p.xy, dx.xy, dy.xy, varyBrightness);
    return color;
}

vec3 concreteColor(vec3 n) {
    vec3 w = n * n;
    w *= w;
    w /= w.x + w.y + w.z;
    vec3 p = point * vec3(1., -1., 1.);
    vec3 base = projectStone(albedo, p / 4.6, w, true);
    vec3 weather = projectStone(albedo, p / 11.7 + .37, w, true);
    base = mix(base, weather, .32);

    bool onTop = halfSize.x > 0.;
    vec2 edges = halfSize - abs(texCoord);
    float depth = max(0., onTop ? min(edges.x, edges.y) : texCoord.x);
    float across = (point.x + point.z) / 2.8;
    float v = min(.42, .008 + depth * (onTop ? .72 : .142));
    vec2 continuous = vec2(across * .54, v);
    vec2 dx = dFdx(continuous), dy = dFdy(continuous);
    float stain = onTop ? 1. - smoothstep(.01, .19, depth)
                        : (1. - smoothstep(.75, 2.8, depth))
                          * smoothstep(-.92, -.52, n.y);
    float moisture = .8;
    if (stain > 0.) {
        vec2 cell = vec2(floor(across), 7.);
        vec2 uv = vec2(fract(across) * .54, v);
        vec2 a = uv + vec2(.41 + .18 * patchRandom(cell).x, 0.);
        vec2 b = uv + vec2(-.13 + .18 * patchRandom(cell + vec2(1,0)).x, 0.);
        vec3 streaks = mix(layerColor(albedo, a, dx, dy),
                           layerColor(albedo, b, dx, dy),
                           smoothstep(.29, .71, fract(across)));
        vec3 grime = 1. - smoothstep(vec3(.005), vec3(.19), streaks);
        vec3 burn = max(vec3(0.), 1. - (1. - base) / (1. - .18 * grime));
        base = mix(base, burn, .75 * stain);
        moisture += .2 * stain * grime.g;
    }
    vec3 moss = projectStone(mouldMap, p / 6.8 + .61, w, false);
    float olive = (moss.g - moss.b) / (moss.g + .012);
    float growth = .55 * smoothstep(.155, .315, olive) * moisture;
    return mix(base, moss, growth);
}

void main() {
    vec3 n = normalize(facing);
    result = vec4(shade(concreteColor(n) * tint, n, vec3(0.), false), 1.);
}

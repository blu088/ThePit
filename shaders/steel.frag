#version 330 core
flat in vec4 steelCrop;

void main() {
    vec2 uv = texCoord * steelCrop.zw;
    vec2 dx = dFdx(uv), dy = dFdy(uv);
    if (texels > 0) {
        float pitch = 4.6 / float(texels);
        vec2 cell = (floor(texCoord / pitch) + .5) * pitch;
        uv = cell * steelCrop.zw;
        float footprint = pitch * abs(steelCrop.z);
        if (max(length(dx),length(dy)) < footprint) {
            dx = vec2(footprint, 0.);
            dy = vec2(0., footprint);
        }
    }
    vec2 grid = uv / .15;
    vec2 cell = floor(grid);
    vec2 blend = smoothstep(.24, .76, fract(grid));
    vec3 oxide = vec3(0.);
    for (int i = 0; i < 4; ++i) {
        vec2 corner = vec2(i & 1, i >> 1);
        vec2 weight = mix(1. - blend, blend, corner);
        vec3 r = patchRandom(cell + corner + steelCrop.xy);
        vec2 center = vec2(.17,.17) + r.xy * vec2(.26,.66);
        vec2 offset = (grid - cell - corner) * .15;
        vec2 sampleUV = center + (r.z < .5 ? offset : offset.yx);
        vec3 patchColor = textureGrad(albedo, sampleUV,
            r.z < .5 ? dx : dx.yx, r.z < .5 ? dy : dy.yx).rgb;
        oxide += patchColor * weight.x * weight.y;
    }
    vec3 stone = (vec3(.037,.028,.022) + oxide * 1.44) * tint;
    result = vec4(shade(stone, normalize(facing), vec3(0.), true), 1.);
}

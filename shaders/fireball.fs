#version 330

in vec2 vUv;

uniform sampler2D texture0;
uniform float frame;      // 0 .. frames-1
uniform float frames;     // tile count in the atlas
uniform float tiles;      // tiles per row/column
uniform float inset;      // one texel in tile UV space
uniform float intensity;
uniform float opacity;

out vec4 fragColor;

vec4 sample_tile(float index, vec2 uv)
{
    vec2 cell = vec2(mod(index, tiles), floor(index / tiles));
    vec2 tuv = (cell + inset + uv * (1.0 - 2.0 * inset)) / tiles;
    return texture(texture0, tuv);
}

void main()
{
    float f = clamp(frame, 0.0, frames - 1.0);
    float i0 = floor(f);
    float i1 = min(i0 + 1.0, frames - 1.0);
    float blend = f - i0;
    vec4 texel = mix(sample_tile(i0, vUv), sample_tile(i1, vUv), blend);

    fragColor = vec4(texel.rgb * texel.a * intensity, texel.a * opacity);
}

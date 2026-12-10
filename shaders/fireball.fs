#version 330

in vec2 vUv;

uniform sampler2D texture0;
uniform float frame;      // 0 .. frames-1
uniform float frames;     // tile count in the atlas
uniform float intensity;
uniform float opacity;

out vec4 fragColor;

void main()
{
    const float kTiles = 8.0;
    const float kInset = 1.0 / 128.0;

    float index = clamp(floor(frame), 0.0, frames - 1.0);
    vec2 cell = vec2(mod(index, kTiles), floor(index / kTiles));
    vec2 uv = (cell + kInset + vUv * (1.0 - 2.0 * kInset)) / kTiles;

    vec4 texel = texture(texture0, uv);
    fragColor = vec4(texel.rgb * texel.a * intensity, texel.a * opacity);
}

#version 330

in vec2 fragTexCoord;
out vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 resolution;
uniform float amount;

void main()
{
    vec2 uv = fragTexCoord;
    vec2 texel = 1.0 / resolution;
    float radius = amount * 16.0;
    vec2 axis = vec2(texel.x * radius, texel.y * radius);
    vec2 diagonal = axis * 0.70710678;

    vec3 color = texture(texture0, uv).rgb * 0.16;
    color += texture(texture0, uv + vec2(axis.x, 0.0)).rgb * 0.11;
    color += texture(texture0, uv - vec2(axis.x, 0.0)).rgb * 0.11;
    color += texture(texture0, uv + vec2(0.0, axis.y)).rgb * 0.11;
    color += texture(texture0, uv - vec2(0.0, axis.y)).rgb * 0.11;

    color += texture(texture0, uv + vec2(diagonal.x, diagonal.y)).rgb * 0.07;
    color += texture(texture0, uv + vec2(-diagonal.x, diagonal.y)).rgb * 0.07;
    color += texture(texture0, uv + vec2(diagonal.x, -diagonal.y)).rgb * 0.07;
    color += texture(texture0, uv - vec2(diagonal.x, diagonal.y)).rgb * 0.07;

    vec2 wide = axis * 2.0;
    color += texture(texture0, uv + vec2(wide.x, 0.0)).rgb * 0.03;
    color += texture(texture0, uv - vec2(wide.x, 0.0)).rgb * 0.03;
    color += texture(texture0, uv + vec2(0.0, wide.y)).rgb * 0.03;
    color += texture(texture0, uv - vec2(0.0, wide.y)).rgb * 0.03;

    fragColor = vec4(color, 1.0);
}

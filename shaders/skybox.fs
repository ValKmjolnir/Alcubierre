#version 330

in vec3 fragPosition;

uniform samplerCube skybox;
uniform vec3 velocity;

out vec4 fragColor;

#include "common/relativity.glsl"

void main() {
    vec3 dir = normalize(fragPosition);
    fragColor = vec4(sky_color(dir, dir), 1.0);
}

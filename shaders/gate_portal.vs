#version 330

in vec3 vertexPosition;

uniform mat4 mvp;

out vec2 fragLocal;

void main() {
    fragLocal = vertexPosition.xy;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}

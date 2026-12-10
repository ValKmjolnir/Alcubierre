#version 330

in vec3 vertexPosition;

uniform mat4 mvp;
uniform vec3 projPosition;
uniform vec3 planeU;
uniform vec3 planeV;
uniform float radius;

out vec2 vUv;

void main()
{
    vUv = vertexPosition.xy * 0.5 + 0.5;

    vec3 world = projPosition
               + (planeU * vertexPosition.x + planeV * vertexPosition.y) * radius;

    gl_Position = mvp * vec4(world, 1.0);
}

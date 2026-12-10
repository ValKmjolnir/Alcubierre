#version 330

in vec3 vertexPosition;

uniform mat4 mvp;
uniform vec3 projPosition;
uniform vec3 planeU;      // in-plane axis, random orientation per detonation
uniform vec3 planeV;
uniform float radius;

out vec2 vLocal;

void main()
{
    vLocal = vertexPosition.xy;

    vec3 world = projPosition
               + (planeU * vertexPosition.x + planeV * vertexPosition.y) * radius;

    gl_Position = mvp * vec4(world, 1.0);
}

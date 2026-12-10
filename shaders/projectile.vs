#version 330

// Input vertex attributes
in vec3 vertexPosition;

// Input uniform attributes
uniform mat4 mvp;
uniform vec3 projPosition;  // Projectile position (world space)
uniform vec3 streakAxis;    // Screen-space travel direction, stretched axis
uniform vec3 sideAxis;      // Perpendicular to streakAxis, thin axis
uniform float halfLength;   // World units along streakAxis
uniform float halfWidth;    // World units along sideAxis

out vec2 vLocal;

void main()
{
    vLocal = vertexPosition.xy;

    vec3 world = projPosition
               + streakAxis * (vertexPosition.x * halfLength)
               + sideAxis * (vertexPosition.y * halfWidth);

    gl_Position = mvp * vec4(world, 1.0);
}

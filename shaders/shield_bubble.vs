#version 330

in vec3 vertexPosition;
in vec3 vertexNormal;

uniform mat4 mvp;
uniform mat4 matModel;

out vec3 fragPosition;
out vec3 fragNormal;
out vec3 localDir;

void main()
{
    vec4 world = matModel * vec4(vertexPosition, 1.0);
    fragPosition = world.xyz;
    fragNormal = mat3(transpose(inverse(matModel))) * vertexNormal;

    // The mesh is a unit sphere, so the local vertex position is already the
    // unit-sphere direction the fragment shader needs.
    localDir = vertexPosition;

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}

#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;

out vec4 fragColor;

void main()
{
    fragColor = texture(texture0, fragTexCoord);
}

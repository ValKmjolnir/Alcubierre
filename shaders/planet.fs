#version 330

in vec3 fragPosition;
in vec3 fragNormal;
in vec2 fragTexCoord;

uniform sampler2D texture0;
uniform vec3 sunDirection;
uniform vec3 sunColor;
uniform vec3 albedo;
uniform vec3 atmosphereColor;
uniform vec3 ambient;
uniform vec3 cameraPosition;
uniform float rimStrength;

out vec4 fragColor;

void main()
{
    vec3 normal = normalize(fragNormal);
    vec3 sunDir = normalize(sunDirection);
    vec3 viewDir = normalize(cameraPosition - fragPosition);

    vec3 surface = albedo * texture(texture0, fragTexCoord.yx).rgb;

    float ndl = dot(normal, sunDir);

    float terminator = smoothstep(-0.08, 0.12, ndl);
    float diff = max(ndl, 0.0) * terminator;

    vec3 color = surface * sunColor * diff;
    float sky = clamp(ndl * 0.5 + 0.5, 0.0, 1.0);
    color += surface * ambient * sky * sky;

    // Thin atmospheric haze that hugs the limb instead of replacing the
    // sunlit surface with a pale white band.
    float rim = pow(1.0 - clamp(dot(normal, viewDir), 0.0, 1.0), 4.0);
    float lit = smoothstep(-0.15, 0.35, ndl);
    vec3 haze = atmosphereColor * (rimStrength * 0.55);
    color = mix(color, haze, rim * lit * 0.7);

    fragColor = vec4(color, 1.0);
}

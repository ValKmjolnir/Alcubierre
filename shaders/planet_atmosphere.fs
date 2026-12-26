#version 330

in vec3 fragPosition;

uniform vec3 atmosphereColor;
uniform vec3 sunDirection;
uniform vec3 cameraPosition;
uniform vec3 planetCenter;
uniform float planetRadius;
uniform float scaleHeight;
uniform float intensity;

out vec4 fragColor;

void main()
{
    vec3 rayDir = normalize(fragPosition - cameraPosition);
    vec3 toCenter = planetCenter - cameraPosition;
    float t = dot(toCenter, rayDir);
    vec3 rel = cameraPosition + rayDir * t - planetCenter;
    float impact = length(rel);

    float radius = max(planetRadius, 1e-4);
    float altitude = (impact - radius) / radius
        / max(scaleHeight, 1e-4);

    // The exponential has already faded out beyond the shell and well inside
    // the disc; reject early so most planet pixels skip the shading math.
    if (altitude < -3.0 || altitude > 7.0) {
        discard;
    }

    float density = altitude >= 0.0 ? exp(-altitude) : exp(altitude);
    vec3 limbDir = rel / max(impact, 1e-4);
    float lit = smoothstep(-0.10, 0.30, dot(sunDirection, limbDir));

    fragColor = vec4(atmosphereColor * (density * lit * intensity), 1.0);
}

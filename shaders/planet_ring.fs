#version 330

in vec3 fragPosition;
in vec3 fragNormal;

uniform vec3 planetCenter;
uniform float planetRadius;
uniform float ringInner;
uniform float ringOuter;
uniform vec3 ringColor;
uniform vec3 sunDirection;
uniform vec3 sunColor;

out vec4 fragColor;

float soft_gap(float r, float center, float half_width, float feather)
{
    return smoothstep(half_width, half_width + feather, abs(r - center));
}

void main()
{
    vec3 rel = fragPosition - planetCenter;
    float r = length(rel) / max(planetRadius, 1e-4);
    if (r < ringInner || r > ringOuter) {
        discard;
    }

    float inner_dust = smoothstep(ringInner, ringInner + 0.10, r)
        * (1.0 - smoothstep(1.46, 1.56, r));
    float b_ring = smoothstep(1.44, 1.54, r)
        * (1.0 - smoothstep(1.88, 1.96, r));
    float a_ring = smoothstep(1.99, 2.05, r)
        * (1.0 - smoothstep(ringOuter - 0.10, ringOuter, r));

    float cassini = soft_gap(r, 1.95, 0.045, 0.03);
    float encke = soft_gap(r, 2.21, 0.015, 0.012);
    float edge = smoothstep(ringInner, ringInner + 0.05, r)
        * (1.0 - smoothstep(ringOuter - 0.05, ringOuter, r));

    float density = edge
        * clamp(inner_dust * 0.28 + b_ring * 0.90 + a_ring * 0.64, 0.0, 1.0)
        * cassini * encke;
    if (density < 0.01) {
        discard;
    }

    float ang = atan(rel.y, rel.x);
    float bands = 0.55 + 0.24 * sin(r * 46.0)
        + 0.13 * sin(r * 101.0 + 1.3)
        + 0.08 * sin(r * 19.0 + 2.1);
    float fine = 0.5 + 0.5 * sin(r * 233.0 + sin(ang * 3.0) * 0.8);
    float grain = 0.5 + 0.5 * sin(ang * 4.0 + r * 23.0 + sin(r * 60.0));
    float shade = clamp(0.70 + 0.30 * bands + 0.05 * fine + 0.05 * grain, 0.0, 1.15);

    vec3 dark = ringColor * 0.52;
    vec3 mid = ringColor;
    vec3 pale = ringColor * 1.16 + vec3(0.03);
    vec3 color = mix(dark, mid, smoothstep(0.25, 0.65, shade));
    color = mix(color, pale, smoothstep(0.68, 1.0, shade));

    vec3 L = normalize(sunDirection);
    vec3 N = normalize(fragNormal);
    float lit = 0.45 + 0.55 * abs(dot(N, L));

    float b = dot(rel, L);
    float c = dot(rel, rel) - planetRadius * planetRadius;
    float disc = b * b - c;
    float shadow = (b < 0.0 && disc > 0.0) ? 1.0 : 0.0;
    float light = lit * mix(1.0, 0.08, shadow);

    color *= sunColor * light;
    color += ringColor * 0.06;

    fragColor = vec4(color, clamp(density * 0.92, 0.0, 0.92));
}

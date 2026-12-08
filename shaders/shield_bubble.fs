#version 330

#define MAX_HITS 8

in vec3 fragPosition;
in vec3 fragNormal;
in vec3 localDir;

uniform vec3 hitDir[MAX_HITS];      // impact direction on the unit sphere
uniform float hitAge[MAX_HITS];     // 0 = fresh, 1 = gone
uniform float hitStrength[MAX_HITS];
uniform int hitCount;
uniform vec3 shieldColor;
uniform vec3 shieldRadii;           // half axes of the bubble, world units
uniform vec3 viewPos;

out vec4 fragColor;

// Hex cell size is in world units (1 unit = 10 m): the ellipsoid is about
// 4.5:1 on a corvette, so measuring hexagons on the normalized unit sphere
// would squash them into long ellipses.
const float kCellSizeWorld = 0.55;
const float kSpotRadius = 0.42;
const float kRingReach = 1.60;

// Distance from a hex centre to its edge: 0 at the centre, 0.5 at the edge.
float hex_edge(vec2 p)
{
    const vec2 s = vec2(1.0, 1.7320508);
    vec4 c = floor(vec4(p, p - vec2(0.5, 1.0)) / s.xyxy) + 0.5;
    vec4 h = vec4(p - c.xy * s, p - (c.zw + 0.5) * s);
    vec2 d = (dot(h.xy, h.xy) < dot(h.zw, h.zw)) ? h.xy : h.zw;
    d = abs(d);
    return max(dot(d, normalize(vec2(1.0, 1.7320508))), d.x);
}

void main()
{
    vec3 dir = normalize(localDir);
    vec3 normal = normalize(fragNormal);
    vec3 view = normalize(viewPos - fragPosition);

    float energy = 0.0;
    float core = 0.0;
    float total = 0.0;

    for (int i = 0; i < MAX_HITS; i++) {
        if (i >= hitCount) {
            break;
        }

        vec3 h = normalize(hitDir[i]);
        float age = clamp(hitAge[i], 0.0, 1.0);
        float life = 1.0 - age;
        total += life;
        float strength = clamp(hitStrength[i], 0.4, 3.0);
        float radius = kSpotRadius * clamp(sqrt(strength), 0.8, 1.25);

        float d = length(dir - h);
        if (d >= radius * (kRingReach + 0.30)) {
            continue;
        }

        // Lattice frame in hull-local world units, anchored on the bubble
        // surface: tangent offsets are projected onto the tangent plane at the
        // impact, so the cells stay regular regardless of the ellipsoid scale.
        vec3 hitPoint = h * shieldRadii;
        vec3 surfaceNormal = normalize(hitPoint / (shieldRadii * shieldRadii));
        vec3 helper = (abs(surfaceNormal.y) > 0.9) ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
        vec3 tangent = normalize(cross(helper, surfaceNormal));
        vec3 bitangent = cross(surfaceNormal, tangent);

        vec3 offset = dir * shieldRadii - hitPoint;
        offset -= surfaceNormal * dot(offset, surfaceNormal);

        vec2 p = vec2(dot(offset, tangent), dot(offset, bitangent)) / kCellSizeWorld;
        float edge = hex_edge(p);
        float aa = max(fwidth(edge) * 1.5, 0.002);
        float lines = smoothstep(0.5 - aa, 0.5, edge);

        float falloff = pow(max(1.0 - d / radius, 0.0), 2.0);

        float ringRadius = radius * (0.15 + (kRingReach - 0.15) * age);
        float ring = exp(-pow((d - ringRadius) / (radius * 0.18), 2.0))
                   * (1.0 - age * age);

        energy += falloff * life * (0.35 + 1.25 * lines) * strength + ring * 0.18;
        core += exp(-pow(d / (radius * 0.22), 2.0)) * life * strength;
    }

    // A faint fresnel rim makes the whole shell readable for the moment it is
    // lit, instead of only the impact patch. It uses the summed hit energy so
    // an impact on the far side still shows as an outline.
    float rim = pow(1.0 - abs(dot(normal, view)), 3.0);
    float glow = energy + rim * clamp(total, 0.0, 1.0) * 0.06;

    if (glow <= 0.01) {
        discard;
    }

    // Ships lit by the star reach pure white, so an additive shell would be
    // invisible on the hull. Alpha blending tints the hull instead.
    vec3 color = mix(shieldColor, vec3(0.82, 0.93, 1.0),
                     clamp(core * 0.70, 0.0, 1.0));

    fragColor = vec4(color, clamp(glow, 0.0, 0.95));
}

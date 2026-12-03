#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;

uniform vec3 cameraPos;
uniform vec3 holeDir;
uniform vec3 diskNormal;
uniform float shadowAngle;
uniform float quadHalfAngle;
uniform float time;
uniform float opacity;
uniform vec3 velocity;
uniform samplerCube skybox;

out vec4 fragColor;

vec3 rotate_axis(vec3 v, vec3 axis, float angle) {
    float c = cos(angle);
    float s = sin(angle);
    return v * c + cross(axis, v) * s + axis * dot(axis, v) * (1.0 - c);
}

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float amplitude = 0.5;
    for (int i = 0; i < 3; i++) {
        v += amplitude * noise(p);
        p *= 2.07;
        amplitude *= 0.5;
    }
    return v;
}

// The hole sits one unit away along holeDir, so a disk radius of R subtends
// roughly R radians. Returns the radius of the ray/disk-plane hit and whether
// that point is on the near side of the hole (1.0) or behind it (0.0).
float disk_hit(vec3 dir, out vec3 rel, out float front) {
    rel = vec3(0.0);
    front = 0.0;

    float denom = dot(dir, diskNormal);
    if (abs(denom) < 1e-5) {
        return -1.0;
    }

    float t = dot(holeDir, diskNormal) / denom;
    if (t <= 0.0) {
        return -1.0;
    }

    vec3 hit = dir * t;
    rel = hit - holeDir;
    front = step(dot(hit, holeDir), 1.0);
    return length(rel);
}

// Must match skybox.fs: the sky behind the hole is aberrated and beamed by the
// same observer velocity, otherwise the quad edge shows against the sky pass.
vec3 sky_color(vec3 dir) {
    vec3 velDir = normalize(velocity + 0.0001);
    float beta = min(length(velocity), 0.9);

    float ct = dot(dir, velDir);
    float ctStar = clamp((ct - beta) / (1.0 - beta * ct), -1.0, 1.0);

    vec3 perp = dir - velDir * ct;
    float plen = length(perp);
    vec3 sampleDir = (plen > 1e-4)
        ? velDir * ctStar + (perp / plen) * sqrt(max(0.0, 1.0 - ctStar * ctStar))
        : dir;

    vec3 color = texture(skybox, sampleDir).rgb;

    float gamma = 1.0 / sqrt(max(0.001, 1.0 - beta * beta));
    float delta = 1.0 / (gamma * max(1e-3, 1.0 - beta * ctStar));
    float shift = clamp((delta - 1.0) / (delta + 1.0), -1.0, 1.0);

    float boost = delta * delta;
    float lift = 1.0 / (1.0 + 0.5 * log2(max(boost, 1.0)));

    color = pow(clamp(color * boost, 0.0, 1.0), vec3(lift));
    color *= vec3(1.0 - 0.08 * shift, 1.0 + 0.02 * shift, 1.0 + 0.10 * shift);
    color += vec3(0.045, 0.047, 0.051) * max(boost - 1.0, 0.0);
    return color;
}

// Same relativistic beaming, applied to the hole's own emission (photon ring
// and disk) so it brightens with the observer like the sky. Identity at rest.
void observer_beaming(vec3 dir, out float boost, out float shift) {
    vec3 velDir = normalize(velocity + 0.0001);
    float beta = min(length(velocity), 0.9);

    float ct = dot(dir, velDir);
    float ctStar = clamp((ct - beta) / (1.0 - beta * ct), -1.0, 1.0);

    float gamma = 1.0 / sqrt(max(0.001, 1.0 - beta * beta));
    float delta = 1.0 / (gamma * max(1e-3, 1.0 - beta * ctStar));

    boost = delta * delta;
    shift = clamp((delta - 1.0) / (delta + 1.0), -1.0, 1.0);
}

void main() {
    vec3 d = normalize(fragPosition - cameraPos);
    vec3 L = normalize(holeDir);

    float ct = dot(d, L);
    if (ct < 0.0) {
        discard;
    }

    float theta = acos(clamp(ct, -1.0, 1.0));
    float rn = theta / shadowAngle;

    float beam_boost;
    float beam_shift;
    observer_beaming(d, beam_boost, beam_shift);
    float beam_lift = 1.0 / (1.0 + 0.5 * log2(max(beam_boost, 1.0)));
    vec3 beam_tint = vec3(
        1.0 - 0.08 * beam_shift,
        1.0 + 0.02 * beam_shift,
        1.0 + 0.10 * beam_shift);

    vec3 axis = cross(d, L);
    float axis_len = length(axis);
    axis = axis_len > 1e-4 ? axis / axis_len : vec3(0.0, 1.0, 0.0);

    // Deflection toward the hole: strong near the photon sphere, weak far out.
    float deflection = min(2.6, 0.9 / max(rn - 0.85, 0.05)) * shadowAngle;
    vec3 bent = rotate_axis(d, axis, deflection);

    vec3 sky_direct = sky_color(d);
    vec3 sky_bent = sky_color(bent);
    float edge_fade = 1.0 - smoothstep(0.86, 1.0, theta / quadHalfAngle);
    vec3 color = mix(sky_direct, sky_bent, edge_fade);

    float shadow = 1.0 - smoothstep(1.0, 1.04, rn);
    color = mix(color, vec3(0.0), shadow);

    float photon_ring = exp(-pow((rn - 1.04) / 0.03, 2.0));
    vec3 ring_color = vec3(1.0, 0.74, 0.44) * photon_ring * 0.45;
    ring_color = pow(min(ring_color * beam_boost, vec3(1.1)), vec3(beam_lift))
        * beam_tint;
    color += ring_color;

    vec3 rel;
    float front;
    float radius = disk_hit(d, rel, front);

    float inner = shadowAngle * 1.30;
    float outer = shadowAngle * 4.20;
    if (radius > inner && radius < outer) {
        float t = (radius - inner) / (outer - inner);
        vec3 disk_color = mix(
            vec3(1.0, 0.93, 0.82), vec3(1.0, 0.36, 0.09), pow(t, 0.55));

        vec3 e1 = normalize(cross(diskNormal, L));
        vec3 e2 = cross(diskNormal, e1);
        float angle = atan(dot(rel, e2), dot(rel, e1));

        float band = 0.55 + 0.75 * fbm(
            vec2(angle * 2.0 + time * 0.03, rn * 5.0 - time * 0.10));
        band += 0.18 * fbm(
            vec2(angle * 7.0, rn * 2.0));

        float heat = 1.0 / (1.0 + pow(inner / radius, 1.8));
        float dens = 0.55 + 0.55 * band;

        vec3 vel = normalize(cross(diskNormal, rel));
        float beta = clamp(0.50 * inner / radius, 0.2, 0.55);
        float mu = dot(vel, -d);
        float beaming = pow(1.0 / max(1.0 - beta * mu, 0.45), 1.2);

        float mask = smoothstep(inner, inner * 1.05, radius)
            * (1.0 - smoothstep(outer * 0.93, outer, radius));
        float occluded = (front > 0.5) ? 0.0 : shadow;

        vec3 emission = disk_color * (0.25 + 0.50 * heat) * dens * beaming * 0.85;
        emission = min(emission, vec3(1.1));
        emission = pow(emission * beam_boost, vec3(beam_lift)) * beam_tint;
        color = mix(color, emission, mask * (1.0 - occluded) * 0.95);
    }

    fragColor = vec4(color, opacity);
}

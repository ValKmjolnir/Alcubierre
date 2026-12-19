#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;

uniform vec3 cameraPos;
uniform vec3 holeDir;
uniform vec3 diskNormal;
uniform vec3 diskTint;
uniform float shadowAngle;
uniform float quadHalfAngle;
uniform float time;
uniform float opacity;
uniform vec3 velocity;
uniform int subSteps;
uniform samplerCube skybox;

out vec4 fragColor;

// The hole sits at a finite distance from the observer; the distance is derived
// from shadowAngle so the shadow keeps its apparent size.
const float kCriticalImpact = 1.4142;   // Newtonian capture radius, in rs
const float kGrav = 1.0;
const float kDiskInner = 1.55;
const float kDiskOuter = 7.50;
const float kSlabHalf = 0.10;
const float kDensityScale = 7.0;
const int kSlabSamples = 3;
const int kMaxSteps = 40;
// Geometric sub-steps inside each march step. A single 0.25r chord lets a ray
// that grazes the plane cross it twice while both endpoints stay on the same
// side, so the extra layer flickers on along a line. Refining only the bend and
// the crossing test adds no march steps, so the step budget stays where it is.
// The count is the "Black hole" quality setting in the menu; kMaxSubSteps is
// only the upper bound of the loop.
const int kMaxSubSteps = 4;
const float kEscapeRadius = 30.0;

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

// Must match skybox.fs: the sky behind the hole is aberrated and beamed by the
// same observer velocity, otherwise the quad edge shows against the sky pass.
// Only the sample direction is lensed; the beaming follows the screen direction
// so the lensed copy keeps the brightness of the sky pass instead of painting a
// brighter disc over it.
vec3 sky_color(vec3 dir, vec3 beam_dir) {
    vec3 velDir = normalize(velocity + 0.0001);
    float beta = min(length(velocity), 0.9);

    float ct = dot(dir, velDir);
    float ctStar = clamp((ct - beta) / (1.0 - beta * ct), -1.0, 1.0);

    vec3 perp = dir - velDir * ct;
    float plen = length(perp);
    vec3 sampleDir = (plen > 1e-4)
        ? velDir * ctStar + (perp / plen) * sqrt(max(0.0, 1.0 - ctStar * ctStar))
        : dir;

    vec3 color = textureGrad(skybox, sampleDir,
                             dFdx(sampleDir) * 0.5, dFdy(sampleDir) * 0.5).rgb;

    float beam_ct = dot(beam_dir, velDir);
    float beam_ct_star = clamp(
        (beam_ct - beta) / (1.0 - beta * beam_ct), -1.0, 1.0);

    float gamma = 1.0 / sqrt(max(0.001, 1.0 - beta * beta));
    float delta = 1.0 / (gamma * max(1e-3, 1.0 - beta * beam_ct_star));
    float shift = clamp((delta - 1.0) / (delta + 1.0), -1.0, 1.0);

    float boost = delta * delta;
    float lift = 1.0 / (1.0 + 0.5 * log2(max(boost, 1.0)));

    color = pow(clamp(color * boost, 0.0, 1.0), vec3(lift));
    color *= vec3(1.0 - 0.08 * shift, 1.0 + 0.02 * shift, 1.0 + 0.10 * shift);
    color += vec3(0.045, 0.047, 0.051) * max(boost - 1.0, 0.0);
    return color;
}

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

// Optical depth and emission of the accretion slab at one point. Brightness is
// kept under 1.0 on purpose: the scene target is 8-bit, anything hotter clips
// to white and the filaments disappear.
vec3 disk_sample(vec3 rel, vec3 rd, vec3 n, vec3 L,
                 float boost, float lift, vec3 beam_tint, out float sigma) {
    sigma = 0.0;

    float r = length(rel);
    if (r < kDiskInner || r > kDiskOuter) {
        return vec3(0.0);
    }

    float t = (r - kDiskInner) / (kDiskOuter - kDiskInner);

    vec3 e1 = normalize(cross(n, L));
    vec3 e2 = cross(n, e1);
    float angle = atan(dot(rel, e2), dot(rel, e1));

    // Shear the azimuth by log(radius) so the filaments trail the orbit instead
    // of reading as concentric rings. Sampled on a circle in noise space: atan()
    // jumps by 2*pi along -e1, and an (angle, radius) lookup would draw that
    // jump as a straight seam across the disk.
    float spin = angle + 3.2 * log(max(r, 0.6)) - time * 0.05;
    vec2 ring = vec2(cos(spin), sin(spin));
    float clump = fbm(ring * 2.6 + vec2(r * 0.55, 0.0));
    float streak = noise(ring * 20.0 + vec2(r * 1.30, 0.0));
    float grain = noise(ring * 33.0 + vec2(r * 2.60, 0.0));

    // Threshold the layered noise so the slab breaks into dark lanes and bright
    // filaments instead of a smooth haze.
    float texture = 0.60 * clump + 0.28 * streak + 0.12 * grain;
    float filament = smoothstep(0.32, 0.64, texture);

    float radial = smoothstep(0.0, 0.07, t) * (1.0 - smoothstep(0.78, 1.0, t));
    sigma = kDensityScale * radial * (0.10 + 1.30 * filament);

    float heat = clamp(
        1.0 - pow(t, 0.85) + 0.40 * (filament - 0.5), 0.0, 1.0);

    vec3 cool = diskTint * diskTint;
    vec3 mid = diskTint;
    vec3 hot = mix(vec3(1.0), diskTint, 0.18);
    vec3 col = (heat < 0.5)
        ? mix(cool, mid, heat * 2.0)
        : mix(mid, hot, (heat - 0.5) * 2.0);

    float beta = clamp(0.55 * kDiskInner / max(r, kDiskInner), 0.22, 0.52);
    vec3 vel = normalize(cross(n, rel));
    float mu = dot(vel, -rd);
    float doppler = pow(1.0 / max(1.0 - beta * mu, 0.45), 1.2);
    float grav = sqrt(max(1.0 - 0.9 / r, 0.0));

    float rim = smoothstep(0.10, 0.0, t);
    col *= (0.26 + 1.02 * heat) * doppler * grav;
    col += diskTint * rim * 0.55 * rim;
    col = pow(min(col * boost, vec3(1.35)), vec3(lift)) * beam_tint;
    return col;
}

void main() {
    vec3 d = normalize(fragPosition - cameraPos);
    vec3 L = normalize(holeDir);

    float ct = dot(d, L);
    if (ct < 0.0) {
        discard;
    }

    float theta = acos(clamp(ct, -1.0, 1.0));
    float distance = kCriticalImpact / max(tan(shadowAngle), 1e-4);
    float impact = distance * sin(theta);

    // Outside the disk nothing is drawn; let the skybox pass show through
    // instead of sampling the cubemap a second time.
    if (impact > kDiskOuter + 0.5) {
        discard;
    }

    float beam_boost;
    float beam_shift;
    observer_beaming(d, beam_boost, beam_shift);
    float beam_lift = 1.0 / (1.0 + 0.5 * log2(max(beam_boost, 1.0)));
    vec3 beam_tint = vec3(
        1.0 - 0.10 * beam_shift,
        1.0 + 0.02 * beam_shift,
        1.0 + 0.12 * beam_shift);

    vec3 n = normalize(diskNormal);
    vec3 center = L * distance;

    vec3 pos = vec3(0.0);
    vec3 ray = d;
    vec3 accum = vec3(0.0);
    float trans = 1.0;
    bool captured = false;
    bool escaped = false;

    float prev_side = dot(pos - center, n);

    int steps = clamp(subSteps, 1, kMaxSubSteps);
    float inv_steps = 1.0 / float(steps);

    // Distance travelled and where the last slab hit was. A second crossing that
    // is still sitting on top of the previous one would double the slab, so its
    // weight fades in with the separation instead of popping in.
    float travelled = 0.0;
    float last_hit = -1000.0;

    for (int i = 0; i < kMaxSteps; i++) {
        vec3 rel = pos - center;
        float radius = length(rel);

        if (radius < 1.0) {
            captured = true;
            break;
        }
        if (radius > kEscapeRadius && dot(rel, ray) > 0.0) {
            escaped = true;
            break;
        }

        float step = clamp(0.25 * radius, 0.08, 2.5);
        if (radius > kDiskOuter) {
            step = 3.0;
        }

        float substep = step * inv_steps;
        for (int s = 0; s < kMaxSubSteps; s++) {
            if (s >= steps) {
                break;
            }
            vec3 sub_rel = pos - center;
            float sub_radius = length(sub_rel);

            vec3 prev_pos = pos;
            ray = normalize(ray - (substep * kGrav / (sub_radius * sub_radius))
                                  * (sub_rel / sub_radius));
            pos += ray * substep;

            float side = dot(pos - center, n);
            if (side * prev_side < 0.0) {
                float f = prev_side / (prev_side - side);
                vec3 hit = mix(prev_pos, pos, f) - center;
                // Layer separation is measured per march step, not per sub-step:
                // the de-duplication threshold is tuned to the step scale, and
                // shrinking the measuring ruler by the sub-step count would dim
                // the secondary image that the threshold is not meant to touch.
                float step_end = travelled + step;
                float layer = smoothstep(0.10, 0.45, step_end - last_hit);
                last_hit = step_end;

                // Path through the slab: short when the ray is near face-on, long
                // when it grazes the plane. That length sets the optical depth, but
                // the texture samples stay bunched around the crossing point: spread
                // over the whole path they would land tens of pixels apart and read
                // as three offset copies of the pattern instead of one field.
                float slant = max(abs(dot(ray, n)), 0.05);
                float path = min(2.0 * kSlabHalf / slant, 4.0);
                float ds = path / float(kSlabSamples);
                float spread = min(path, 0.30);

                for (int k = 0; k < kSlabSamples; k++) {
                    float offset = ((float(k) + 0.5) / float(kSlabSamples) - 0.5) * spread;
                    float sigma;
                    vec3 c = disk_sample(hit + ray * offset, ray, n, L,
                                         beam_boost, beam_lift, beam_tint, sigma);
                    float a = (1.0 - exp(-sigma * ds)) * layer;
                    accum += trans * c * a;
                    trans *= 1.0 - a;
                }
                if (trans < 0.02) {
                    break;
                }
            }
            prev_side = side;
        }
        travelled += step;
        if (trans < 0.02) {
            break;
        }
    }

    // A ray inside the photon sphere is captured even if the march never reached
    // r < 1; the analytic test keeps the shadow edge clean.
    if (impact < kCriticalImpact) {
        captured = true;
    }

    vec3 color;
    if (captured) {
        color = accum;
    } else {
        // Hand the lensed sky back to the plain view direction as the ray
        // approaches the cut, so the border of the quad is exactly the sky pass
        // and not a rim where the beaming changes direction.
        float edge = smoothstep(kDiskOuter, kDiskOuter + 0.5, impact);
        vec3 sky = sky_color(normalize(mix(ray, d, edge)), d);

        // Only the emission fades in with the preview. The sky and the shadow
        // stay opaque: a half-transparent copy of the sky is a disc of its own
        // once warp beaming lifts the background.
        color = opacity * accum + (1.0 - opacity * (1.0 - trans)) * sky;

        float ring = exp(-pow((impact - kCriticalImpact) / 0.045, 2.0));
        vec3 ring_color = mix(vec3(1.0), diskTint, 0.30) * ring * 0.85;
        ring_color = pow(min(ring_color * beam_boost, vec3(1.2)),
                         vec3(beam_lift)) * beam_tint;
        color += trans * ring_color * opacity;
    }

    fragColor = vec4(color, 1.0);
}

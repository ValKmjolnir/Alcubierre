#version 330

in vec2 vLocal;

uniform float progress;   // 0 at detonation, 1 when the burst is gone
uniform float seed;       // per-explosion offset so no two look alike
uniform float intensity;

out vec4 fragColor;

float hash12(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float value_noise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash12(i), hash12(i + vec2(1.0, 0.0)), u.x),
               mix(hash12(i + vec2(0.0, 1.0)), hash12(i + vec2(1.0, 1.0)), u.x),
               u.y);
}

float fbm(vec2 p)
{
    float v = 0.55 * value_noise(p);
    v += 0.30 * value_noise(p * 2.03 + 11.7);
    v += 0.15 * value_noise(p * 4.01 + 23.1);
    return v;
}

void main()
{
    float r = length(vLocal);
    if (r > 1.0) discard;

    float t = clamp(progress, 0.0, 1.0);
    vec2 offset = vec2(seed * 0.613, seed * 0.271);

    float fade = 1.0 - smoothstep(0.45, 1.0, t);
    if (fade <= 0.001) discard;

    // The flame front runs outward from the core, and its radius wobbles so the
    // shell never reads as a perfect circle. It keeps travelling while it fades,
    // and stops well short of the quad edge so the ring is never clipped.
    float wobble = fbm(vLocal * 2.2 + offset) - 0.5;
    float front = mix(0.03, 0.72, 1.0 - pow(1.0 - t, 1.6));
    float shell_radius = front + wobble * mix(0.30, 0.05, t);
    float width = mix(0.07, 0.16, t);
    float band = (r - shell_radius) / width;
    float shell = exp(-band * band);

    // The core burns out early; from then on only the expanding ring is left.
    float core = (1.0 - smoothstep(0.0, shell_radius, r))
               * (1.0 - smoothstep(0.06, 0.38, t));

    if (shell * 1.15 + core * 0.85 < 0.004) discard;

    float grain = 0.55 + 0.75 * fbm(vLocal * 4.5 - vec2(0.0, t * 1.4) + offset);
    float flame = (shell * 1.15 + core * 0.85) * grain;
    flame *= fade;

    vec3 low = vec3(0.55, 0.10, 0.02);
    vec3 mid = vec3(1.00, 0.58, 0.18);
    vec3 hot = vec3(1.00, 0.97, 0.86);
    vec3 color = mix(low, mid, smoothstep(0.05, 0.50, flame));
    color = mix(color, hot, smoothstep(0.50, 1.15, flame));

    float alpha = clamp(flame, 0.0, 1.0) * 0.70;
    fragColor = vec4(color * flame * intensity, alpha);
}

#version 330

in vec2 fragLocal;

uniform float portalTime;
uniform vec3 portalColor;
uniform float portalIntensity;

out vec4 fragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float value_noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 w = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, w.x), mix(c, d, w.x), w.y);
}

float fbm(vec2 p) {
    float sum = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; ++i) {
        sum += amp * value_noise(p);
        p = p * 2.03 + vec2(17.3, 9.1);
        amp *= 0.5;
    }
    return sum;
}

void main() {
    float r = length(fragLocal);
    if (r >= 1.0) {
        discard;
    }

    float theta = atan(fragLocal.y, fragLocal.x);
    float t = portalTime;

    // Spiral noise fields sweep on circles, so the atan seam stays invisible.
    float a1 = theta + r * 3.4 - t * 0.30;
    vec2 p1 = vec2(cos(a1), sin(a1)) * (2.4 + r * 2.6);
    float n1 = fbm(p1);

    float a2 = theta - r * 5.2 + t * 0.52;
    vec2 p2 = vec2(cos(a2), sin(a2)) * (3.6 + r * 5.0);
    float n2 = fbm(p2 + vec2(t * 0.05, 0.0));

    float bodyA = smoothstep(0.32, 0.80, n1);
    float bodyB = smoothstep(0.40, 0.86, n2);

    float ripple = 0.5 + 0.5 * sin(r * 24.0 - t * 2.0 + n1 * 2.2);
    float rings = pow(ripple, 5.0);

    float arm1 = pow(max(0.0, cos(theta * 3.0 + r * 6.5 - t * 0.9)), 12.0);
    float arm2 = pow(max(0.0, cos(theta * 5.0 - r * 4.5 + t * 0.62)), 16.0);
    float filamentMask = 0.55 + 0.45 * smoothstep(0.1, 0.85, r);
    float filaments = (arm1 * 0.65 + arm2 * 0.35) * filamentMask
                    * smoothstep(0.25, 0.75, n2);

    float sparks = smoothstep(0.80, 0.94, value_noise(
        vec2(cos(a1 - 0.7), sin(a1 - 0.7)) * (7.0 + r * 9.0)
        + vec2(t * 0.17, -t * 0.11)));
    sparks *= smoothstep(0.08, 0.30, r);

    float boundary = 1.0 - smoothstep(0.965, 1.0, r);
    float rim = smoothstep(0.84, 0.975, r) * (1.0 - smoothstep(0.975, 1.0, r));
    rim *= 0.75 + 0.25 * sin(theta * 16.0 + t * 1.4);

    float core = exp(-r * r / 0.030);
    float halo = exp(-r * r / 0.16);
    float pulse = 0.86 + 0.10 * sin(t * 1.6) + 0.04 * sin(t * 4.1 + 1.3);

    float film = (bodyA * 0.34 + bodyB * 0.22)
               * (0.25 + 0.75 * smoothstep(0.0, 0.85, r));
    float brightness = film * 0.55 + rings * 0.18 + filaments * 0.55
                     + sparks * 0.65 + rim * 0.75 + halo * 0.32 + core * 1.25;
    brightness *= boundary * pulse * portalIntensity;

    float hotMix = clamp(core * 0.95 + filaments * 0.35 + rim * 0.4
                       + sparks * 0.5, 0.0, 1.0);
    vec3 hotColor = mix(portalColor, vec3(1.0), 0.78);
    vec3 color = mix(portalColor, hotColor, hotMix);

    fragColor = vec4(color * brightness, 1.0);
}

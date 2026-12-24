// Shared observer-motion sky math. The skybox pass and the black hole's sky
// must use identical aberration and beaming or the quad edge shows against
// the sky pass. Requires `velocity` and `skybox` uniforms in the includer.

vec3 aberrate_direction(vec3 dir, vec3 velDir, float beta) {
    float ct = dot(dir, velDir);
    float ctStar = clamp((ct - beta) / (1.0 - beta * ct), -1.0, 1.0);

    vec3 perp = dir - velDir * ct;
    float plen = length(perp);
    return (plen > 1e-4)
        ? velDir * ctStar + (perp / plen) * sqrt(max(0.0, 1.0 - ctStar * ctStar))
        : dir;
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

// Only the sample direction is lensed; the beaming follows beam_dir so the
// black hole's lensed copy keeps the brightness of the sky pass instead of
// painting a brighter disc over it.
vec3 sky_color(vec3 dir, vec3 beam_dir) {
    vec3 velDir = normalize(velocity + 0.0001);
    float beta = min(length(velocity), 0.9);

    vec3 sampleDir = aberrate_direction(dir, velDir, beta);
    vec3 color = textureGrad(skybox, sampleDir,
                             dFdx(sampleDir) * 0.5, dFdy(sampleDir) * 0.5).rgb;

    float boost, shift;
    observer_beaming(beam_dir, boost, shift);
    float lift = 1.0 / (1.0 + 0.5 * log2(max(boost, 1.0)));

    color = pow(clamp(color * boost, 0.0, 1.0), vec3(lift));
    color *= vec3(1.0 - 0.08 * shift, 1.0 + 0.02 * shift, 1.0 + 0.10 * shift);
    color += vec3(0.045, 0.047, 0.051) * max(boost - 1.0, 0.0);
    return color;
}

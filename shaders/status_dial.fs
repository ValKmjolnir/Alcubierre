#version 330

in vec2 fragPos;
out vec4 fragColor;

uniform vec2 u_origin;
uniform vec2 u_size;
uniform float u_radius;
uniform float u_border_width;
uniform float u_ring_width;
uniform vec4 u_background;
uniform vec4 u_border;
uniform vec4 u_track;
uniform float u_ring_radius[4];
uniform float u_fraction[4];
uniform float u_ghost[4];
uniform vec4 u_colors[4];

const float TWO_PI = 6.28318530718;

float disk_coverage(float dist, float radius)
{
    float d = dist - radius;
    float w = max(fwidth(d), 1e-4);
    return clamp(0.5 - d / w, 0.0, 1.0);
}

float ring_coverage(float dist, float radius, float half_width)
{
    float d = abs(dist - radius) - half_width;
    float w = max(fwidth(d), 1e-4);
    return clamp(0.5 - d / w, 0.0, 1.0);
}

float arc_coverage(float angle, float end_angle, float radius)
{
    if (end_angle <= 0.0001) {
        return 0.0;
    }
    if (end_angle >= TWO_PI - 0.0001) {
        return 1.0;
    }
    float d_angle;
    if (angle <= end_angle) {
        d_angle = -min(angle, end_angle - angle);
    } else {
        d_angle = min(angle - end_angle, TWO_PI - angle);
    }
    return clamp(0.5 - d_angle * radius, 0.0, 1.0);
}

vec4 blend_over(vec4 dst, vec4 src)
{
    float a = src.a + dst.a * (1.0 - src.a);
    if (a <= 1e-5) {
        return vec4(0.0);
    }
    vec3 rgb = (src.rgb * src.a
        + dst.rgb * dst.a * (1.0 - src.a)) / a;
    return vec4(rgb, a);
}

void main()
{
    vec2 center = u_origin + u_size * 0.5;
    vec2 p = fragPos - center;
    float dist = length(p);
    vec4 canvas = vec4(0.0);

    float bg_radius = max(u_radius - u_border_width, 0.0);
    float cover = disk_coverage(dist, bg_radius);
    canvas = blend_over(canvas,
        vec4(u_background.rgb, u_background.a * cover));

    float border_radius = u_radius - u_border_width * 0.5;
    cover = ring_coverage(dist, border_radius, u_border_width * 0.5);
    canvas = blend_over(canvas,
        vec4(u_border.rgb, u_border.a * cover));

    float angle = atan(p.x, -p.y);
    if (angle < 0.0) {
        angle += TWO_PI;
    }
    float half_ring = u_ring_width * 0.5;
    for (int i = 0; i < 4; i++) {
        float r = u_ring_radius[i];
        float ring = ring_coverage(dist, r, half_ring);
        canvas = blend_over(canvas,
            vec4(u_track.rgb, u_track.a * ring));

        vec4 color = u_colors[i];
        float ghost = arc_coverage(
            angle, u_ghost[i] * TWO_PI, r);
        canvas = blend_over(canvas,
            vec4(color.rgb, color.a * 0.35 * ring * ghost));

        float fraction = arc_coverage(
            angle, u_fraction[i] * TWO_PI, r);
        canvas = blend_over(canvas,
            vec4(color.rgb, color.a * ring * fraction));
    }

    fragColor = canvas;
}

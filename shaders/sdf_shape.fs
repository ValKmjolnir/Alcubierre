#version 330

in vec2 fragPos;
out vec4 fragColor;

uniform vec4 u_rect;
uniform vec4 u_params;
uniform vec4 u_color;

const float TWO_PI = 6.28318530718;

float coverage(float d)
{
    float w = max(fwidth(d), 1e-4);
    return clamp(0.5 - d / w, 0.0, 1.0);
}

void main()
{
    vec2 center = u_rect.xy + u_rect.zw * 0.5;
    vec2 p = fragPos - center;
    float r = length(p);

    float inner = u_params.x;
    float outer = u_params.y;
    float start = u_params.z;
    float span = u_params.w;

    float ring_distance = inner <= 0.0
        ? r - outer
        : max(r - outer, inner - r);
    float alpha = coverage(ring_distance);
    if (alpha <= 0.0) {
        discard;
    }

    if (span < TWO_PI - 1e-4) {
        float angle = atan(p.y, p.x);
        float rel = mod(angle - start, TWO_PI);
        float margin;
        if (rel <= span) {
            margin = -min(rel, span - rel);
        } else {
            margin = min(rel - span, TWO_PI - rel);
        }
        alpha *= clamp(0.5 - margin * r, 0.0, 1.0);
    }

    fragColor = vec4(u_color.rgb, u_color.a * alpha);
}

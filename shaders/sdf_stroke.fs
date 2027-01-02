#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

out vec4 finalColor;

void main()
{
    // fragTexCoord.x is the signed distance from the centreline measured in
    // half-widths: |x| == 1 is the stroke edge and aa converts to pixels.
    float d = abs(fragTexCoord.x);
    float aa = max(fwidth(d), 1e-4);
    float cover = clamp(0.5 - (d - 1.0) / aa, 0.0, 1.0);
    if (cover <= 0.0) {
        discard;
    }
    finalColor = vec4(fragColor.rgb, fragColor.a * cover);
}

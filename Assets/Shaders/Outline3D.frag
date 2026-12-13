#version 460 core

out vec4 color;

uniform vec3 outlineColor;

uniform sampler2D maskTex;
uniform float radius;
uniform float thickness;
uniform float maxAlpha;

void main()
{
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 size = textureSize(maskTex, 0);

    if (texelFetch(maskTex, p, 0).r > 0.5) discard;

    int r = int(ceil(radius));
    float minDist = radius + 1.0;

    for (int y = -r; y <= r; y++)
    {
        for (int x = -r; x <= r; x++)
        {
            ivec2 q = p + ivec2(x, y);
            if (q.x < 0 || q.y < 0 || q.x >= size.x || q.y >= size.y) continue;
            if (texelFetch(maskTex, q, 0).r > 0.5) minDist = min(minDist, length(vec2(x, y)));
        }
    }

    if (minDist > radius) discard;

    float a = 1.0 - smoothstep(thickness, radius, minDist);
    color = vec4(outlineColor, a * maxAlpha);
}
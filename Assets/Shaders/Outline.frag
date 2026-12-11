#version 460 core

out vec4 color;

uniform vec3 outlineColor;

// 3D
uniform sampler2D maskTex;
uniform float radius;
uniform float thickness;
uniform float maxAlpha;

// 2D
layout (location = 0) in vec2 inPos;

uniform mat4 transform;
uniform mat4 view;
uniform mat4 projection;

uniform vec4 vsColor;
uniform float vsOutline;
uniform vec4 vsOutlineColor;

out VS_OUT {
    vec4 color;
    vec4 outlineColor;
    float outlineWidth;
} vs_out;

void main() {
    gl_Position = projection * view * transform * vec4(inPos, 0.0, 1.0);
    vs_out.color = vsColor;
    vs_out.outlineColor = vsOutlineColor;
    vs_out.outlineWidth = vsOutline;
}

//void main()
//{
//    ivec2 p = ivec2(gl_FragCoord.xy);
//    ivec2 size = textureSize(maskTex, 0);

//    if (texelFetch(maskTex, p, 0).r > 0.5) discard;

    //int r = int(ceil(radius));
    //float minDist = radius + 1.0;

    //for (int y = -r; y <= r; y++)
    //{
      //  for (int x = -r; x <= r; x++)
        //{
          //  ivec2 q = p + ivec2(x, y);
            //if (q.x < 0 || q.y < 0 || q.x >= size.x || q.y >= size.y) continue;
            //if (texelFetch(maskTex, q, 0).r > 0.5) minDist = min(minDist, length(vec2(x, y)));
        //}
    //}

    //if (minDist > radius) discard;

    //float a = 1.0 - smoothstep(thickness, radius, minDist);
    //color = vec4(outlineColor, a * maxAlpha);
//}
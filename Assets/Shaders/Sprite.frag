#version 460 core
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D spriteTexture;
uniform float ambientStrength = 1.0f;
uniform float isOutline = 0.0f;
uniform float brightness = 1.0f;

uniform vec4 color;
uniform vec4 uvRect;
uniform vec2 flip;

void main()
{
    vec2 uv = vUV;
    if (flip.x > 0.5) uv.x = 1.0 - uv.x;
    if (flip.y > 0.5) uv.y = 1.0 - uv.y;
    uv = uvRect.xy + uv * uvRect.zw;

    vec4 texColor = texture(spriteTexture, uv) * color;
    if (texColor.a < 0.01) discard;
    FragColor = isOutline == 0.0f ? vec4(texColor.rgb * brightness * ambientStrength , texColor.a) : vec4(vec3(0.3f,0.7f,1.0f)* brightness,1.0f);  
}
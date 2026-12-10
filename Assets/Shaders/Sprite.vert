#version 460 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUV;

uniform mat4 modelViewProj;   // World
uniform int screenMode;       // 0 = World, 1 = Screen
uniform vec2 screenPos;       // Center of the screen in pixels
uniform vec2 screenSize;      // Size of the screen in pixels
uniform vec2 viewportSize;    // Size of the viewport in pixels

out vec2 vUV;

void main()
{
    vUV = aUV;

    if (screenMode == 1)
    {
        vec2 pixel = screenPos + vec2(aPos.x, -aPos.y) * screenSize;

        vec2 ndc = vec2(pixel.x / viewportSize.x * 2.0 - 1.0, 1.0 - pixel.y / viewportSize.y * 2.0);
        gl_Position = vec4(ndc, 0.0, 1.0);
    }
    else
    {
        gl_Position = modelViewProj * vec4(aPos.xy * screenSize, aPos.z, 1.0);
    }
}
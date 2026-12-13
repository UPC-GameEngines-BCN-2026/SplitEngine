#version 460 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUV;

uniform mat4 modelViewProj;
uniform vec2 screenSize;
uniform float outlineWidth;

out vec2 vUv;

void main()
{
	vec2 size = screenSize + vec2(outlineWidth * 2.0);
	vec2 scale = size / screenSize;
	vUv = (aUV - 0.5) * scale + 0.5;
	gl_Position = modelViewProj * vec4(aPos.xy * size, aPos.z, 1.0);
}
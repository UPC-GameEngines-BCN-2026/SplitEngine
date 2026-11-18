#version 460 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;
layout (location = 3) in vec3 tangent;

uniform mat4 modelViewProj;

float outlineSize = 1.0f;

void main()
{
	vFragPos = aPosition;
	vNormal = aNormal;
	vUV = aUV;
	gl_Position = modelViewProj * vec4(vFragPos, 1.0f);

	vec3 offsetPosition = aPosition + vFragPos * outlineSize;  
	gl_Position = modelViewProj * vec4(offsetPosition, 1.0f);
}
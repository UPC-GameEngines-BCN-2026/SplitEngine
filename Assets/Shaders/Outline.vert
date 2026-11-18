#version 460 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;

uniform mat4 modelViewProj;

float outlineSize = 1.0f;

void main()
{
	vec3 offsetPosition = aPosition + aNormal * outlineSize;  
	gl_Position = modelViewProj * vec4(offsetPosition, 1);
}
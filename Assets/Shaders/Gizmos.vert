#version 460 core

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec4 inColor;
uniform mat4 viewProj;
out vec4 vColor;

void main()
{
	vColor = inColor;
	gl_Position = viewProj * vec4(inPos, 1.0);
}
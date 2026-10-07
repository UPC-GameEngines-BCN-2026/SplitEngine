#version 460 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;
layout (location = 3) in vec3 tangent;

uniform mat4 modelViewProj;

out vec3 vNormal;
out vec2 vUV;

void main()
{
	vNormal = aNormal;
	vUV = aUV;
	gl_Position = modelViewProj * vec4(aPosition, 1.0f);
};
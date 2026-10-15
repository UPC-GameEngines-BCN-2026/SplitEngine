#version 460 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;
layout (location = 3) in vec3 tangent;

uniform mat4 modelViewProj;
uniform mat4 model;
uniform mat3 normalMatrix;

out vec3 vFragPos;
out vec3 vNormal;
out vec2 vUV;

void main()
{
	vFragPos = aPosition;
	vNormal = aNormal;
	vUV = aUV;
	gl_Position = modelViewProj * vec4(vFragPos, 1.0f);
}
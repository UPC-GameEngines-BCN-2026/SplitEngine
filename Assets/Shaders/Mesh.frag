#version 460 core

in vec3 vNormal;
in vec2 vUV;

// Only diffuse for now, when the lightining is done I will added the other maps
uniform sampler2D diffuseMap;
uniform int hasDiffuse;
uniform vec3 baseColor;

uniform float brightness;
uniform float isOutline = 0.0;

out vec4 FragColor;

void main()
{
	vec3 color = (hasDiffuse == 1) ? texture(diffuseMap, vUV).rgb : baseColor;
	FragColor = vec4(color * brightness + vec3(isOutline), 1.0);
}
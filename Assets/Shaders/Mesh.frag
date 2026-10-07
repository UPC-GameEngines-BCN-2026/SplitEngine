#version 460 core

in vec3 vNormal;
in vec2 vUV;

uniform sampler2D diffuseTexture;
uniform int hasTexture;
uniform float isOutline;
uniform float brightness;
out vec4 FragColor;

void main()
{
	vec3 color = (hasTexture == 1) ? texture(diffuseTexture, vUV).rgb : normalize(vNormal) * 0.5f + 0.5f;
	FragColor = vec4(color * brightness + vec3(isOutline), 1.0f);
}
#version 460 core

in vec3 vertexColor;
uniform float ambientStrength = 0.15f;
uniform float isOutline;
uniform float brightness;
out vec4 FragColor;

void main()
{
   FragColor = vec4(vertexColor * brightness * ambientStrength, 1.0f) + vec4(isOutline, isOutline, isOutline, isOutline);
};
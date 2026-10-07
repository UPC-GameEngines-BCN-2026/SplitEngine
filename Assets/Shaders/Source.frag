#version 460 core

in vec3 vertexColor;
uniform float isOutline;
uniform float brightness;
out vec4 FragColor;

void main()
{
   FragColor = vec4(vertexColor * brightness, 1.0f) + vec4(isOutline, isOutline, isOutline, isOutline);
};
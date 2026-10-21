#version 460 core

in vec3 vertexColor;
uniform float ambientStrength = 1.0f;
uniform float isOutline = 0.0f;
uniform float brightness = 1.0f;
out vec4 FragColor;

void main()
{
   FragColor = isOutline == 0.0f ? vec4(vertexColor * brightness * ambientStrength , 1.0f) : vec4(vec3(0.3f,0.7f,1.0f)* brightness,1.0f);  
};
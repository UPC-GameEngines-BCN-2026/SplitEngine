#version 460 core

layout (location = 0) in vec3 aPosition;

uniform mat4 modelViewProj;

void main(){

    gl_Position =  modelViewProj * vec4(aPosition,1);

}
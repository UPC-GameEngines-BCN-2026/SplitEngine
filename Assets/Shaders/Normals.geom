#version 460 core

layout (triangles) in;
layout (line_strip, max_vertices = 8) out;

uniform mat4 modelViewProj; // Model View Projection Matrix

uniform float length = 0.5;
uniform bool isVertex = false;
uniform bool isTriangle = false;

vec3 colorVertex = vec3(1.0, 0.0, 1.0);
vec3 colorTriangle = vec3(1.0, 1.0, 0.0);

in vec3 vertex_normal[];

out vec3 vertex_color;

void main()
{
    vec4 v0 = gl_in[0].gl_Position;
    vec4 v1 = gl_in[1].gl_Position;
    vec4 v2 = gl_in[2].gl_Position;
    vec4 n0 = v0 + vec4(vertex_normal[0] * length, 0.0);
    vec4 n1 = v1 + vec4(vertex_normal[1] * length, 0.0);
    vec4 n2 = v2 + vec4(vertex_normal[2] * length, 0.0);

    if (isVertex)
    {
        vertex_color = colorVertex;

        gl_Position = modelViewProj * v0;
        EmitVertex();

        gl_Position = modelViewProj * n0;
        EmitVertex();
        EndPrimitive();

        gl_Position = modelViewProj * v1;
        EmitVertex();

        gl_Position = modelViewProj * n1;
        EmitVertex();
        EndPrimitive();

        gl_Position = modelViewProj * v2;
        EmitVertex();

        gl_Position = modelViewProj * n2;
        EmitVertex();
        EndPrimitive();
    }

    if (isTriangle)
    {
        vertex_color = colorTriangle;

        gl_Position = modelViewProj * ((v0+v1+v2)/3);
        EmitVertex();
        
        gl_Position = modelViewProj * ((n0+n1+n2)/3);
        EmitVertex();
        EndPrimitive();
    }

}

#version 460 core

layout (triangles) in;
layout (line_strip, max_vertices = 2) out;

uniform mat4 modelViewProj; // Model View Projection Matrix

uniform float length = 0.5;
uniform vec3 color = vec3(1.0, 0.0, 1.0);

in vec3 vertex_normal[];

out vec3 vertex_color;

void main()
{
    vec3 normal = vertex_normal[0] + vertex_normal[1] + vertex_normal[2];
    normal = normal / 3;

    vertex_color = color;

    vec4 v0 = gl_in[0].gl_Position + gl_in[1].gl_Position + gl_in[2].gl_Position;
    v0 = v0 / 3;
    gl_Position = modelViewProj * v0;
    EmitVertex();

    vec4 v1 = v0 + vec4(normal * length, 0.0);
    gl_Position = modelViewProj * v1;
    EmitVertex();

    EndPrimitive();
}

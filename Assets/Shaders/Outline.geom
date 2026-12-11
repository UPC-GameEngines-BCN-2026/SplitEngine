#version 460 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

out vec4 fsColor;

in VS_OUT {
    vec4 color;
    vec4 outlineColor;
    float outlineWidth;
} gs_in[];

void main() {
    // Draw main triangle (passthrough)
    fsColor = gs_in[0].color;
    gl_Position = gl_in[0].gl_Position;
    EmitVertex();
    gl_Position = gl_in[1].gl_Position;
    EmitVertex();
    gl_Position = gl_in[2].gl_Position;
    EmitVertex();

    // ===UNKNOWN===
    // Outline the object (WIP)
    fsColor = gs_in[0].outlineColor;

    EndPrimitive();
}
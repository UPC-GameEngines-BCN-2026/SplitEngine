
#version 460 core

out vec2 uv;

// Draws a triangle that fills the screen, later used on Grid.frag to project every pixel to world positions and draw on it
void main()
{
    vec2 vertPos = vec2(
        gl_VertexID == 1 ? 3.0 : -1.0,
        gl_VertexID == 2 ? 3.0 : -1.0
    );

    uv = vertPos * 0.5 + 0.5;
    gl_Position = vec4(vertPos, 0.0, 1.0);
}
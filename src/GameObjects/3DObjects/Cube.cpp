#include "Cube.h"
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Components/Renderer.h"

Cube::Cube() { }

void Cube::CreateCube(GLuint _shaderProgram, float _h, float _w, float _d, std::vector<float> _c)
{
    SetName("Cube");

    h = _h; //height
    w = _w; //width
    d = _d; //depth
    c = _c; //color 

    verticesList =
    {
    //  Position                      Color
        -0.5f*w, -0.5f*h, -0.5f*d,    c[0], c[1], c[2],
        0.5f*w, -0.5f*h, -0.5f*d,     c[0], c[1], c[2],
        0.5f*w, 0.5f*h, -0.5f*d,      c[0], c[1], c[2],
        -0.5f*w, 0.5f*h, -0.5f*d,     c[0], c[1], c[2],
        -0.5f*w, -0.5f*h, 0.5f*d,     c[0], c[1], c[2],
        0.5f*w, -0.5f*h, 0.5f*d,      c[0], c[1], c[2],
        0.5f*w, 0.5f*h, 0.5f*d,       c[0], c[1], c[2],
        -0.5f*w, 0.5f*h, 0.5f*d,      c[0], c[1], c[2],
    };

    NUM_INDICES = 36;
    indicesList =
    {
        // Top face
        3, 2, 6,
        6, 7, 3,
        // Bottom face
        0, 1, 5,
        5, 4, 0,
        // Left face
        0, 4, 7,
        7, 3, 0,
        // Right face
        1, 5, 6,
        6, 2, 1,
        // Back face
        0, 1, 2,
        2, 3, 0,
        // Front face
        4, 5, 6,
        6, 7, 4,
    };

    AddComponent<Renderer>();
    GetComponent<Renderer>()->verticesList = verticesList;
    GetComponent<Renderer>()->indicesList = indicesList;
    GetComponent<Renderer>()->NUM_INDICES = NUM_INDICES;
    GetComponent<Renderer>()->shaderProgram = _shaderProgram;
}
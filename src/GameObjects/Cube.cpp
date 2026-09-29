#include "Cube.h"
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


Cube::Cube(){}

bool Cube::Start() {
    return true;
}


bool Cube::CreateCube(GLuint _shaderProgram, float _h, float _w, float _d, std::vector<float> _c)
{
    shaderProgram = _shaderProgram;
    
    h = _h; //height
    w = _w; //width
    d = _d; //depth
    c = _c; //color 

    cuberVertices =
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
    cubeIndices =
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

    glGenVertexArrays(1, &VAO);

    glGenBuffers(1, &VBO);

    glGenBuffers(1, &EBO);

    // Bind VAO and VBO
    glBindVertexArray(VAO);

    // Link GL_ARRAY_BUFFER to vertices data
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * cuberVertices.size(), cuberVertices.data(), GL_STATIC_DRAW);

    // Link GL_ELEMENT_ARRAY_BUFFER to indices data
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLint) * cubeIndices.size(), cubeIndices.data(), GL_STATIC_DRAW);

    // Define Vertex layout and set attribute index
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

    // Unlink VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // Enable depth test
    glEnable(GL_DEPTH_TEST);

    modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
    isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
    brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");

    return true;
}

bool Cube::Update(float dt,glm::mat4 projectionMatrix, glm::mat4 viewMatrix) //get values, don't pass them
{    
    rot += dt/100;
    /*if (position.y > 5) increase = false;
    else if (-5 > position.y) increase = true;
    if (increase) position.y+=0.01;
    else position.y-=0.01;*/
    glm::mat4 modelMatrix(1.0f);
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rot), glm::vec3(1.0f, 0.0f, 1.0f)); //update rotation
    modelMatrix = glm::translate(modelMatrix, position);                                    //update translation
    modelViewProj = projectionMatrix * viewMatrix * modelMatrix;
    return true;
}

bool Cube::Draw(float dt)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Use shader program & bind VAO
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
    glUniform1f(isOutlineLocation, 0.0f);  // set the value
    glUniform1f(brightnessLocation, 1.0f); // Set the brightness value

    glBindVertexArray(VAO);

    //Draw Cube
    glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);
    return true;
}

bool Cube::CleanUp() {
    // Delete VAO, VBO and shader program
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    return true;
}
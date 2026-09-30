#include "Capsule.h"
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


Capsule::Capsule() {}

bool Capsule::Start() {
    return true;
}

bool Capsule::CreateCapsule(GLuint _shaderProgram, float _h, float _r, std::vector<float> _c)
{
    shaderProgram = _shaderProgram;

    int stackCount = 16; //stack
    int sectorCount = 16; //sectors
    h = _h; //height
    r = _r; //radius
    c = _c; //color

    GLfloat x, y, z, xy;                              // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat stackStep = PI / stackCount;
    GLfloat sectorAngle, stackAngle;

    float offset = h / 2;

    //first vertex
    verticesList.push_back(0.0f);
    verticesList.push_back(offset);
    verticesList.push_back(0.0f);
    verticesList.push_back(c[0]);
    verticesList.push_back(c[1]);
    verticesList.push_back(c[2]);

    for (int i = 1; i < stackCount; ++i)
    {
        stackAngle = PI / 2 - i * stackStep;        // starting from pi/2 to -pi/2
        xy = r * cosf(stackAngle);             // r * cos(u)
        z = r * sinf(stackAngle) + offset;              // r * sin(u)

        // add (sectorCount+1) vertices per stack
        // first and last vertices have same position and normal, but different tex coords
        for (int j = 0; j < sectorCount; ++j)
        {
            sectorAngle = j * sectorStep;           // starting from 0 to 2pi

            // vertex position (x, y, z)
            x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
            y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)
            verticesList.push_back(y);
            verticesList.push_back(z);
            verticesList.push_back(x);
            verticesList.push_back(c[0]);
            verticesList.push_back(c[1]);
            verticesList.push_back(c[2]);
        }
        if (i == stackCount / 2) {
            offset = -offset;
            for (int j = 0; j < sectorCount; ++j)
            {
                sectorAngle = j * sectorStep;           // starting from 0 to 2pi

                // vertex position (x, y, z)
                x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
                y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)
                verticesList.push_back(y);
                verticesList.push_back(offset);
                verticesList.push_back(x);
                verticesList.push_back(c[0]);
                verticesList.push_back(c[1]);
                verticesList.push_back(c[2]);
            } 
        }
    }
    verticesList.push_back(0.0f);
    verticesList.push_back(-r + offset);
    verticesList.push_back(0.0f);
    verticesList.push_back(c[0]);
    verticesList.push_back(c[1]);
    verticesList.push_back(c[2]);

    int k1 = 0;
    int k2 = 1;
    int k1Initial, k2Initial;
    bool last = false;

    for (int i = 0; i < sectorCount; ++i) {
        indicesList.push_back(k1);
        indicesList.push_back(k2);
        indicesList.push_back((k2 % sectorCount) + 1);
        ++k2;
    }

    for (int i = 1; i < stackCount - 1; ++i)
    {
        k1 = 1 + (sectorCount * (i - 1));     // beginning of current stack
        if (stackCount / 2 < i) k1 += sectorCount;
        k2 = k1 + sectorCount;                // beginning of next stack
          
        k1Initial = k1;
        k2Initial = k2;

        for (int j = 0; j < sectorCount; ++j)
        {
            indicesList.push_back(k1);
            if (k1 == (k2Initial - 1)) last = true;
            if (last) {
                indicesList.push_back(k2Initial);
                indicesList.push_back(k1Initial);
            }
            else {
                indicesList.push_back(k2 + 1);
                indicesList.push_back(k1 + 1);
            }

            indicesList.push_back(k1);
            indicesList.push_back(k2);
            if (last) {
                indicesList.push_back(k2Initial);
                last = false;
            }
            else indicesList.push_back(k2 + 1);

            ++k1;
            ++k2;
        }
        if (i == stackCount / 2) {
            for (int j = 0; j < sectorCount; ++j)
            {
                indicesList.push_back(k1);
                if (k1 == (k2Initial - 1)) last = true;
                if (last) {
                    indicesList.push_back(k2Initial);
                    indicesList.push_back(k1Initial);
                }
                else {
                    indicesList.push_back(k2 + 1);
                    indicesList.push_back(k1 + 1);
                }

                indicesList.push_back(k1);
                indicesList.push_back(k2);
                if (last) {
                    indicesList.push_back(k2Initial);
                    last = false;
                }
                else indicesList.push_back(k2 + 1);

                ++k1;
                ++k2;
            }
        }
    }
    for (int i = 0; i < sectorCount; ++i) {
        indicesList.push_back(k2);
        indicesList.push_back(k1 + i);
        indicesList.push_back(k1 + ((i + 1) % sectorCount));
    }

    NUM_INDICES = indicesList.size();

    modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
    isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
    brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");

    glGenVertexArrays(1, &VAO);

    glGenBuffers(1, &VBO);

    glGenBuffers(1, &EBO);

    // Bind VAO and VBO
    glBindVertexArray(VAO);

    // Link GL_ARRAY_BUFFER to vertices data
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * verticesList.size(), verticesList.data(), GL_STATIC_DRAW);

    // Link GL_ELEMENT_ARRAY_BUFFER to indices data
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLint) * indicesList.size(), indicesList.data(), GL_STATIC_DRAW);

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


    return true;
}

bool Capsule::Update(float dt, glm::mat4 projectionMatrix, glm::mat4 viewMatrix) //get values, don't pass them
{
    rot += dt / 100;
    glm::mat4 modelMatrix(1.0f);
    modelMatrix = glm::rotate(modelMatrix, glm::radians(rot), glm::vec3(1.0f, 0.0f, 1.0f)); //update rotation
    modelMatrix = glm::translate(modelMatrix, position);                                    //update translation
    modelViewProj = projectionMatrix * viewMatrix * modelMatrix;
    return true;
}

bool Capsule::Draw(float dt)
{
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

bool Capsule::CleanUp() {
    // Delete VAO, VBO and shader program
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    return true;
}
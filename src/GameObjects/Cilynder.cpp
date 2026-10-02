#include "Cilynder.h"
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Components/Renderer.h"

Cilynder::Cilynder() {}

void Cilynder::CreateCilynder(GLuint _shaderProgram, int _sectorCount, float _rT, float _rB, float _h, std::vector<float> _c)
{
    SetName("Cilynder");

     sectorCount = _sectorCount; //sectors
     rT = _rT; //radius top
     rB = _rB; //radius base
     h = _h; //height
     c = _c; //color (Red)

    GLfloat x, y, z;        // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat sectorAngle;

    z = 0.5f * h;

    //first vertex (center top)
    verticesList.push_back(0.0f);
    verticesList.push_back(z);
    verticesList.push_back(0.0f);
    verticesList.push_back(c[0]);
    verticesList.push_back(c[1]);
    verticesList.push_back(c[2]);

    for (int j = 0; j < sectorCount; ++j)
    {
        sectorAngle = j * sectorStep;           // starting from 0 to 2pi

        // vertex position (x, y, z)
        x = rT*cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = rT*sinf(sectorAngle);             // r * cos(u) * sin(v)
        verticesList.push_back(y);
        verticesList.push_back(z);
        verticesList.push_back(x);
        verticesList.push_back(c[0]);
        verticesList.push_back(c[1]);
        verticesList.push_back(c[2]);
    }

    z = 0.5f * -h;

    for (int j = 0; j < sectorCount; ++j)
    {
        sectorAngle = j * sectorStep;           // starting from 0 to 2pi

        // vertex position (x, y, z)
        x = rB*cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = rB*sinf(sectorAngle);             // r * cos(u) * sin(v)
        verticesList.push_back(y);
        verticesList.push_back(z);
        verticesList.push_back(x);
        verticesList.push_back(c[0]);
        verticesList.push_back(c[1]);
        verticesList.push_back(c[2]);
    }

    //last vertex (center bottom)
    verticesList.push_back(0.0f);
    verticesList.push_back(z);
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
        indicesList.push_back((k2%sectorCount) + 1);
        ++k2;
    }

    /*for (int i = 1; i < 3; ++i)
    {*/
        k1 = 1;     // beginning of current stack
        k2 = k1 + sectorCount;            // beginning of next stack
        k1Initial = k1;
        k2Initial = k2;

        for (int i = 0; i < sectorCount; ++i)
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

        for (int i = 0; i < sectorCount; ++i) {
            indicesList.push_back(k2);
            indicesList.push_back(k1 + i);
            indicesList.push_back(k1 + ((i + 1) % sectorCount));
        }
   
    NUM_INDICES = indicesList.size();

    AddComponent<Renderer>();
    GetComponent<Renderer>()->verticesList = verticesList;
    GetComponent<Renderer>()->indicesList = indicesList;
    GetComponent<Renderer>()->NUM_INDICES = NUM_INDICES;
    GetComponent<Renderer>()->shaderProgram = _shaderProgram;

    return;
}
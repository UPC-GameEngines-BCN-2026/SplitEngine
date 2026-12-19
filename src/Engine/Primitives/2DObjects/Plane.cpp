//#include "Plane.h"
//#include <glad/glad.h>
//#include <SDL3/SDL.h>
//#include <glm/glm.hpp>
//#include <glm/gtc/matrix_transform.hpp>
//#include <glm/gtc/type_ptr.hpp>
//#include "Components/MeshRenderer.h"
//
//namespace Engine
//{
//    Plane::Plane() {}
//
//    void Plane::CreatePlane(GLuint _shaderProgram, float _w, float _d, std::vector<float> _c)
//    {
//        SetName("Plane");
//
//        w = _w; //width
//        d = _d; //depth
//        c = _c; //color
//        float h = 0.0f; //for testing, usually 0.0f
//
//        std::vector<GLfloat> verticesList =
//        {
//            //  Position                      Color
//                -0.5f * w, h, -0.5f * d,     c[0], c[1], c[2],
//                0.5f * w, h, -0.5f * d,      c[0], c[1], c[2],
//                -0.5f * w, 0.0f, 0.5f * d,     c[0], c[1], c[2],
//                0.5f * w, 0.0f, 0.5f * d,       c[0], c[1], c[2],
//        };
//
//        NUM_INDICES = 36;
//        std::vector<GLint> indicesList =
//        {
//            // Face
//            0, 1, 2,
//            2, 1, 3,
//        };
//
//        AddComponent<MeshRenderer>();
//        GetComponent<MeshRenderer>()->verticesList = verticesList;
//        GetComponent<MeshRenderer>()->indicesList = indicesList;
//        GetComponent<MeshRenderer>()->NUM_INDICES = NUM_INDICES;
//    }
//}
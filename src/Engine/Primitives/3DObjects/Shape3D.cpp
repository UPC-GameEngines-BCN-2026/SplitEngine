#include "Shape3D.h"

#include <cmath>
#include <string>
#include <utility>

#include "GameObject/GameObject.h"
#include <Components/SpriteRenderer.h>
#include <Utility/SelectionManager.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/Config.h>

std::shared_ptr<GameObject> Shape3D::Create(ShapeType type, std::shared_ptr<GameObject> parent)
{
    std::string name;
    MeshData mesh;

    switch (type)
    {
    case ShapeType::Cube:     name = "Cube";     mesh = Cube();     break;
    case ShapeType::Sphere:   name = "Sphere";   mesh = Sphere();   break;
    case ShapeType::Capsule:  name = "Capsule";  mesh = Capsule();  break;
    case ShapeType::Cilynder: name = "Cilynder"; mesh = Cilynder(); break;
    case ShapeType::Cone:     name = "Cone";     mesh = Cone();     break;
    default: return nullptr;
    }

    auto go = GameObject::Initialize(name, parent);

    auto renderer = go->AddComponent<MeshRenderer>();
    renderer->verticesList = std::move(mesh.vertices);
    renderer->indicesList = std::move(mesh.indices);

    SelectionManager::Get().ClearSelection();
    SelectionManager::Get().Select(go);

    return go;
}

Shape3D::MeshData Shape3D::Cube(float h, float w, float d, std::vector<float> c)
{
    MeshData mesh;

    mesh.vertices =
    {
        //  Position                      Color
            -0.5f * w, -0.5f * h, -0.5f * d,    c[0], c[1], c[2],
            0.5f * w, -0.5f * h, -0.5f * d,     c[0], c[1], c[2],
            0.5f * w, 0.5f * h, -0.5f * d,      c[0], c[1], c[2],
            -0.5f * w, 0.5f * h, -0.5f * d,     c[0], c[1], c[2],
            -0.5f * w, -0.5f * h, 0.5f * d,     c[0], c[1], c[2],
            0.5f * w, -0.5f * h, 0.5f * d,      c[0], c[1], c[2],
            0.5f * w, 0.5f * h, 0.5f * d,       c[0], c[1], c[2],
            -0.5f * w, 0.5f * h, 0.5f * d,      c[0], c[1], c[2],
    };

    mesh.indices =
    {
        // Top face
        2, 3, 6,
        7, 6, 3,
        // Bottom face
        0, 1, 5,
        5, 4, 0,
        // Left face
        0, 4, 7,
        7, 3, 0,
        // Right face
        5, 1, 6,
        2, 6, 1,
        // Back face
        1, 0, 2,
        3, 2, 0,
        // Front face
        4, 5, 6,
        6, 7, 4,
    };

    return mesh;
}

Shape3D::MeshData Shape3D::Sphere(int stackCount, int sectorCount, float r, std::vector<float> c)
{
    MeshData mesh;
    std::vector<GLfloat>& vertices = mesh.vertices;
    std::vector<GLint>& indices = mesh.indices;

    GLfloat x, y, z, xy;                              // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat stackStep = PI / stackCount;
    GLfloat sectorAngle, stackAngle;

    //first vertex
    vertices.push_back(0.0f);
    vertices.push_back(r);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    for (int i = 1; i < stackCount; ++i)
    {
        stackAngle = PI / 2 - i * stackStep;        // starting from pi/2 to -pi/2
        xy = r * cosf(stackAngle);             // r * cos(u)
        z = r * sinf(stackAngle);              // r * sin(u)

        // add (sectorCount+1) vertices per stack
        // first and last vertices have same position and normal, but different tex coords
        for (int j = 0; j < sectorCount; ++j)
        {
            sectorAngle = j * sectorStep;           // starting from 0 to 2pi

            // vertex position (x, y, z)
            x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
            y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)
            vertices.push_back(y);
            vertices.push_back(z);
            vertices.push_back(x);
            vertices.push_back(c[0]);
            vertices.push_back(c[1]);
            vertices.push_back(c[2]);
        }
    }
    vertices.push_back(0.0f);
    vertices.push_back(-r);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    int k1 = 0;
    int k2 = 1;
    int k1Initial, k2Initial;
    bool last = false;

    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1);
        indices.push_back(k2);
        indices.push_back((k2 % sectorCount) + 1);
        ++k2;
    }

    for (int i = 1; i < stackCount - 1; ++i)
    {
        k1 = 1 + (sectorCount * (i - 1));     // beginning of current stack
        k2 = k1 + sectorCount;            // beginning of next stack
        k1Initial = k1;
        k2Initial = k2;

        for (int j = 0; j < sectorCount; ++j)
        {
            indices.push_back(k1);
            if (k1 == (k2Initial - 1)) last = true;
            if (last) {
                indices.push_back(k2Initial);
                indices.push_back(k1Initial);
            }
            else {
                indices.push_back(k2 + 1);
                indices.push_back(k1 + 1);
            }

            indices.push_back(k1);
            indices.push_back(k2);
            if (last) {
                indices.push_back(k2Initial);
                last = false;
            }
            else indices.push_back(k2 + 1);

            ++k1;
            ++k2;
        }
    }
    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1 + i);
        indices.push_back(k2);

        indices.push_back(k1 + ((i + 1) % sectorCount));
    }

    return mesh;
}

Shape3D::MeshData Shape3D::Capsule(float h, float r, std::vector<float> c)
{
    MeshData mesh;
    std::vector<GLfloat>& vertices = mesh.vertices;
    std::vector<GLint>& indices = mesh.indices;

    int stackCount = 16; //stack
    int sectorCount = 16; //sectors

    GLfloat x, y, z, xy;                              // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat stackStep = PI / stackCount;
    GLfloat sectorAngle, stackAngle;

    float offset = (h - r) / 2;

    //first vertex
    vertices.push_back(0.0f);
    vertices.push_back(offset + r);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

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
            vertices.push_back(y);
            vertices.push_back(z);
            vertices.push_back(x);
            vertices.push_back(c[0]);
            vertices.push_back(c[1]);
            vertices.push_back(c[2]);
        }
        if (i == stackCount / 2) {
            offset = -offset;
            for (int j = 0; j < sectorCount; ++j)
            {
                sectorAngle = j * sectorStep;           // starting from 0 to 2pi

                // vertex position (x, y, z)
                x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
                y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)
                vertices.push_back(y);
                vertices.push_back(offset);
                vertices.push_back(x);
                vertices.push_back(c[0]);
                vertices.push_back(c[1]);
                vertices.push_back(c[2]);
            }
        }
    }
    vertices.push_back(0.0f);
    vertices.push_back(-r + offset);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    int k1 = 0;
    int k2 = 1;
    int k1Initial, k2Initial;
    bool last = false;

    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1);
        indices.push_back(k2);
        indices.push_back((k2 % sectorCount) + 1);
        ++k2;
    }

    for (int i = 1; i < stackCount; ++i)
    {
        k1 = 1 + (sectorCount * (i - 1));     // beginning of current stack
        k2 = k1 + sectorCount;                // beginning of next stack

        k1Initial = k1;
        k2Initial = k2;

        for (int j = 0; j < sectorCount; ++j)
        {
            indices.push_back(k1);
            if (k1 == (k2Initial - 1)) last = true;
            if (last) {
                indices.push_back(k2Initial);
                indices.push_back(k1Initial);
            }
            else {
                indices.push_back(k2 + 1);
                indices.push_back(k1 + 1);
            }

            indices.push_back(k1);
            indices.push_back(k2);
            if (last) {
                indices.push_back(k2Initial);
                last = false;
            }
            else indices.push_back(k2 + 1);

            ++k1;
            ++k2;
        }
    }
    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1 + i);
        indices.push_back(k2);
        indices.push_back(k1 + ((i + 1) % sectorCount));
    }

    return mesh;
}

Shape3D::MeshData Shape3D::Cilynder(int sectorCount, float rT, float rB, float h, std::vector<float> c)
{
    MeshData mesh;
    std::vector<GLfloat>& vertices = mesh.vertices;
    std::vector<GLint>& indices = mesh.indices;

    GLfloat x, y, z;        // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat sectorAngle;

    z = 0.5f * h;

    //first vertex (center top)
    vertices.push_back(0.0f);
    vertices.push_back(z);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    for (int j = 0; j < sectorCount; ++j)
    {
        sectorAngle = j * sectorStep;           // starting from 0 to 2pi

        // vertex position (x, y, z)
        x = rT * cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = rT * sinf(sectorAngle);             // r * cos(u) * sin(v)
        vertices.push_back(y);
        vertices.push_back(z);
        vertices.push_back(x);
        vertices.push_back(c[0]);
        vertices.push_back(c[1]);
        vertices.push_back(c[2]);
    }

    z = 0.5f * -h;

    for (int j = 0; j < sectorCount; ++j)
    {
        sectorAngle = j * sectorStep;           // starting from 0 to 2pi

        // vertex position (x, y, z)
        x = rB * cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = rB * sinf(sectorAngle);             // r * cos(u) * sin(v)
        vertices.push_back(y);
        vertices.push_back(z);
        vertices.push_back(x);
        vertices.push_back(c[0]);
        vertices.push_back(c[1]);
        vertices.push_back(c[2]);
    }

    //last vertex (center bottom)
    vertices.push_back(0.0f);
    vertices.push_back(z);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    int k1 = 0;
    int k2 = 1;
    int k1Initial, k2Initial;
    bool last = false;

    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1);
        indices.push_back(k2);
        indices.push_back((k2 % sectorCount) + 1);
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
        indices.push_back(k1);
        if (k1 == (k2Initial - 1)) last = true;
        if (last) {
            indices.push_back(k2Initial);
            indices.push_back(k1Initial);
        }
        else {
            indices.push_back(k2 + 1);
            indices.push_back(k1 + 1);
        }

        indices.push_back(k1);
        indices.push_back(k2);
        if (last) {
            indices.push_back(k2Initial);
            last = false;
        }
        else indices.push_back(k2 + 1);

        ++k1;
        ++k2;
    }

    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1 + i);
        indices.push_back(k2);
        indices.push_back(k1 + ((i + 1) % sectorCount));
    }

    return mesh;
}

Shape3D::MeshData Shape3D::Cone(int sectorCount, float r, float h, std::vector<float> c)
{
    MeshData mesh;
    std::vector<GLfloat>& vertices = mesh.vertices;
    std::vector<GLint>& indices = mesh.indices;

    GLfloat x, y, z;        // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat sectorAngle;

    z = 0.5f * h;

    //first vertex (center top)
    vertices.push_back(0.0f);
    vertices.push_back(z);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    z = 0.5f * -h;

    for (int j = 0; j < sectorCount; ++j)
    {
        sectorAngle = j * sectorStep;           // starting from 0 to 2pi

        // vertex position (x, y, z)
        x = r * cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = r * sinf(sectorAngle);             // r * cos(u) * sin(v)
        vertices.push_back(y);
        vertices.push_back(z);
        vertices.push_back(x);
        vertices.push_back(c[0]);
        vertices.push_back(c[1]);
        vertices.push_back(c[2]);
    }

    //last vertex (center bottom)
    vertices.push_back(0.0f);
    vertices.push_back(z);
    vertices.push_back(0.0f);
    vertices.push_back(c[0]);
    vertices.push_back(c[1]);
    vertices.push_back(c[2]);

    int k1 = 0;
    int k2 = 1;

    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1);
        indices.push_back(k2);
        indices.push_back((k2 % sectorCount) + 1);
        ++k2;
    }

    /*for (int i = 1; i < 3; ++i)
    {*/
    k1 = 1;     // beginning of current stack
    k2 = k1 + sectorCount;            // beginning of next stack

    for (int i = 0; i < sectorCount; ++i) {
        indices.push_back(k1 + i);
        indices.push_back(k2);
        indices.push_back(k1 + ((i + 1) % sectorCount));
    }

    return mesh;
}
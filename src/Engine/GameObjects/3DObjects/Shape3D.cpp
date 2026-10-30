#include "Shape3D.h"
#include "GameObject/GameObject.h"
#include <Components/SpriteRenderer.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/Config.h>

void Shape3D::CreateShape3D(const ShapeType& _type)
{
    switch (_type)
    {
    case ShapeType::Cube:
        CreateCube();
        break;            
    case ShapeType::Sphere:
        CreateSphere();
        break;
    case ShapeType::Capsule:
        CreateCapsule();
        break;
    case ShapeType::Cilynder:
        CreateCilynder();
        break;
    case ShapeType::Cone:
        CreateCone();
        break;
    }
}

void Shape3D::CreateCube(float _h, float _w, float _d, std::vector<float> _c)
{
    SetName("Cube");

    h = _h; //height
    w = _w; //width
    d = _d; //depth
    c = _c; //color 

    verticesList =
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

    NUM_INDICES = 36;
    indicesList =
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

    AddComponent<MeshRenderer>();
    GetComponent<MeshRenderer>()->verticesList = verticesList;
    GetComponent<MeshRenderer>()->indicesList = indicesList;
    GetComponent<MeshRenderer>()->NUM_INDICES = NUM_INDICES;
}

void Shape3D::CreateSphere(int _stackCount, int _sectorCount, float _r, std::vector<float> _c)
{
    SetName("Sphere");

    stackCount = _stackCount; //stack
    sectorCount = _sectorCount; //sectors
    r = _r; //radius
    c = _c; //color

    GLfloat x, y, z, xy;                              // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat stackStep = PI / stackCount;
    GLfloat sectorAngle, stackAngle;

    //first vertex
    verticesList.push_back(0.0f);
    verticesList.push_back(r);
    verticesList.push_back(0.0f);
    verticesList.push_back(c[0]);
    verticesList.push_back(c[1]);
    verticesList.push_back(c[2]);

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
            verticesList.push_back(y);
            verticesList.push_back(z);
            verticesList.push_back(x);
            verticesList.push_back(c[0]);
            verticesList.push_back(c[1]);
            verticesList.push_back(c[2]);
        }
    }
    verticesList.push_back(0.0f);
    verticesList.push_back(-r);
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
        k2 = k1 + sectorCount;            // beginning of next stack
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
    }
    for (int i = 0; i < sectorCount; ++i) {
        indicesList.push_back(k1 + i);
        indicesList.push_back(k2);

        indicesList.push_back(k1 + ((i + 1) % sectorCount));
    }

    NUM_INDICES = indicesList.size();

    AddComponent<MeshRenderer>();
    GetComponent<MeshRenderer>()->verticesList = verticesList;
    GetComponent<MeshRenderer>()->indicesList = indicesList;
    GetComponent<MeshRenderer>()->NUM_INDICES = NUM_INDICES;
}

void Shape3D::CreateCapsule(float _h, float _r, std::vector<float> _c)
{
    SetName("Capsule");

    int stackCount = 16; //stack
    int sectorCount = 16; //sectors
    h = _h; //height
    r = _r; //radius
    c = _c; //color

    GLfloat x, y, z, xy;                              // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat stackStep = PI / stackCount;
    GLfloat sectorAngle, stackAngle;

    float offset = (h - r) / 2;

    //first vertex
    verticesList.push_back(0.0f);
    verticesList.push_back(offset + r);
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
        indicesList.push_back(k1 + i);
        indicesList.push_back(k2);
        indicesList.push_back(k1 + ((i + 1) % sectorCount));
    }

    NUM_INDICES = indicesList.size();

    AddComponent<MeshRenderer>();
    GetComponent<MeshRenderer>()->verticesList = verticesList;
    GetComponent<MeshRenderer>()->indicesList = indicesList;
    GetComponent<MeshRenderer>()->NUM_INDICES = NUM_INDICES;
}

void Shape3D::CreateCilynder(int _sectorCount, float _rT, float _rB, float _h, std::vector<float> _c)
{
    SetName("Cilynder");

    sectorCount = _sectorCount; //sectors
    rT = _rT; //radius top
    rB = _rB; //radius base
    h = _h; //height
    c = _c; //color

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
        x = rT * cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = rT * sinf(sectorAngle);             // r * cos(u) * sin(v)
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
        x = rB * cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = rB * sinf(sectorAngle);             // r * cos(u) * sin(v)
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
        indicesList.push_back((k2 % sectorCount) + 1);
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
        indicesList.push_back(k1 + i);
        indicesList.push_back(k2);
        indicesList.push_back(k1 + ((i + 1) % sectorCount));
    }

    NUM_INDICES = indicesList.size();

    AddComponent<MeshRenderer>();
    GetComponent<MeshRenderer>()->verticesList = verticesList;
    GetComponent<MeshRenderer>()->indicesList = indicesList;
    GetComponent<MeshRenderer>()->NUM_INDICES = NUM_INDICES;
}

void Shape3D::CreateCone(int _sectorCount, float _r, float _h, std::vector<float> _c)
{
    SetName("Cone");

    sectorCount = _sectorCount; //sectors
    r = _r; //radius
    h = _h; //height
    c = _c; //color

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

    z = 0.5f * -h;

    for (int j = 0; j < sectorCount; ++j)
    {
        sectorAngle = j * sectorStep;           // starting from 0 to 2pi

        // vertex position (x, y, z)
        x = r * cosf(sectorAngle);             // r * cos(u) * cos(v)
        y = r * sinf(sectorAngle);             // r * cos(u) * sin(v)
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
        indicesList.push_back((k2 % sectorCount) + 1);
        ++k2;
    }

    /*for (int i = 1; i < 3; ++i)
    {*/
    k1 = 1;     // beginning of current stack
    k2 = k1 + sectorCount;            // beginning of next stack

    for (int i = 0; i < sectorCount; ++i) {
        indicesList.push_back(k1 + i);
        indicesList.push_back(k2);
        indicesList.push_back(k1 + ((i + 1) % sectorCount));
    }

    NUM_INDICES = indicesList.size();

    AddComponent<MeshRenderer>();
    GetComponent<MeshRenderer>()->verticesList = verticesList;
    GetComponent<MeshRenderer>()->indicesList = indicesList;
    GetComponent<MeshRenderer>()->NUM_INDICES = NUM_INDICES;
}
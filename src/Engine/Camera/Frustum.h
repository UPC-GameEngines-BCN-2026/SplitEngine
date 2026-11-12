#pragma once
#include "Math/Vector3.h"
#include "GameObject/GameObject.h"

struct Plane {
    Vector3 pos{ 0.0f,0.0f,0.0f };
    Vector3 normal = { 0.0f,1.0f,0.0f };
    //float distance = 0.0f; //from origin 

};
class Frustum
{
public:
    Frustum () {};
    bool IsInFrustum(std::shared_ptr<GameObject> gameObject);

    void SetTopFace(Vector3 _pos, Vector3 _normal);
    void SetBottomFace(Vector3 _pos, Vector3 _normal);
    void SetRightFace(Vector3 _pos, Vector3 _normal);
    void SetLeftFace(Vector3 _pos, Vector3 _normal);
    void SetFarFace(Vector3 _pos, Vector3 _normal);
    void SetNearFace(Vector3 _pos, Vector3 _normal);

private:
    Plane topFace;
    Plane bottomFace;
    Plane rightFace;
    Plane leftFace;
    Plane farFace;
    Plane nearFace;
};
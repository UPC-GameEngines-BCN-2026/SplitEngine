#pragma once
#include "Math/Vector3.h"
#include <vector>
#include "Math/Vector4.h"
#include "Utility/AABB.h"

namespace Engine
{
    struct Plane {
        float distance = 0.0f;
        Vector3 normal = { 0.0f,1.0f,0.0f };

    };
    class Frustum
    {
        struct Plane {
            float distance = 0.0f;
            Vector3 normal = { 0.0f,1.0f,0.0f };
            //float distance = 0.0f; //from origin 

        };
        class Frustum
        {
        public:
            Frustum() {};
            bool IsInFrustum(AABB aabb) const;
            bool IsOnPositiveSide(Vector3 point, Plane plane) const;

            void SetTopFace(Vector4 v);
            void SetBottomFace(Vector4 v);
            void SetRightFace(Vector4 v);
            void SetLeftFace(Vector4 v);
            void SetFarFace(Vector4 v);
            void SetNearFace(Vector4 v);

        private:
            std::vector <Plane> planes = std::vector <Plane>(6);
            //Plane topFace;
            //Plane bottomFace;
            //Plane rightFace;
            //Plane leftFace;
            //Plane farFace;
            //Plane nearFace;
        };
    }
}
#include "Raycast.h"

Raycast::Raycast(ImVec2 mousePosition, Vector2 windowSize, Vector3 cameraPosition, Matrix4x4 projectionMatrix, Matrix4x4 viewMatrix) {
    float x = (2.0f * mousePosition.x) / windowSize.x - 1.0f;
    float y = 1.0f - (2.0f * mousePosition.y) / windowSize.y;
    float z = 1.0f;
    Vector3 rayNds = Vector3(x, y, z);

    Vector4 rayClip = Vector4(rayNds.x, rayNds.y, -1.0, 1.0);

    Vector4 rayEye = projectionMatrix.Inverse().MultiplyVector4(rayClip);

    rayEye = Vector4(rayEye.x, rayEye.y, -1.0, 0.0);

    Vector4 rayWor4 = viewMatrix.Inverse().MultiplyVector4(rayEye);
    Vector3 rayDirection = Vector3(rayWor4.x, rayWor4.y, rayWor4.z);
    rayDirection = rayDirection.normalized();

    rayInitialPosition = cameraPosition;
}

// slab method for AABB and ray intersection
// if tNear > tFar then there's no intersection
bool Raycast::IntersectRayAABB(Vector3 boxMin, Vector3 boxMax) {
    Vector3 tMin = Vector3(
        (boxMin.x - rayInitialPosition.x) / rayDirection.x,
        (boxMin.x - rayInitialPosition.y) / rayDirection.y,
        (boxMin.x - rayInitialPosition.z) / rayDirection.z
        );
    Vector3 tMax = Vector3(
        (boxMax.x - rayInitialPosition.x) / rayDirection.x,
        (boxMax.x - rayInitialPosition.y) / rayDirection.y,
        (boxMax.x - rayInitialPosition.z) / rayDirection.z
        );

    float tNear = std::max(std::max(
        std::min(tMin.x, tMax.x),
        std::min(tMin.y, tMax.y)),
        std::min(tMin.z, tMax.z)
    );
    float tFar = std::min(std::min(
        std::max(tMin.x, tMax.x),
        std::max(tMin.y, tMax.y)),
        std::max(tMin.z, tMax.z)
    );

    if (tNear <= tFar) return true;
    else return false;
}
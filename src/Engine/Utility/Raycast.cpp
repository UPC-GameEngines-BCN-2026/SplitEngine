#include "Raycast.h"
#include "PrintLog/Log.h"

Raycast::Raycast(ImVec2 mousePosition, Vector2 windowSize, Vector3 cameraPosition, Matrix4x4 projectionMatrix, Matrix4x4 viewMatrix) {
    LOG(mousePosition.x," ",mousePosition.y);
    float x = (2.0f * (float)mousePosition.x) / (float)windowSize.x - 1.0f;
    float y = 1.0f- (2.0f * (float)mousePosition.y) / (float)windowSize.y;
 
    Vector4 mouseClipSpace = Vector4(x, y, -1.0f, 1.0f);
    Matrix4x4 invertedProjection = projectionMatrix.Inverse();
    Vector4 eyeCoords = invertedProjection.MultiplyVector4(mouseClipSpace);
    Vector4 mouseEyeSpace = Vector4(eyeCoords.x, eyeCoords.y, -1.0f, 0.0f);

    Matrix4x4 invertedView = viewMatrix.Inverse();
    Vector4 rayWorld = invertedView.MultiplyVector4(mouseEyeSpace);
    rayDirection = Vector3(rayWorld.x, rayWorld.y, rayWorld.z);
    rayDirection = rayDirection.normalized();

    rayInitialPosition = cameraPosition;
}

// slab method for AABB and ray intersection
// if tNear > tFar then there's no intersection
void Raycast::IntersectRayAABB(Vector3 boxMin, Vector3 boxMax, std::pair<std::shared_ptr<GameObject>,float>& closestGameObject, const std::shared_ptr<GameObject>& object) {
    Vector3 tMin = Vector3(
        (boxMin.x - rayInitialPosition.x) / rayDirection.x,
        (boxMin.y - rayInitialPosition.y) / rayDirection.y,
        (boxMin.z - rayInitialPosition.z) / rayDirection.z
        );
    Vector3 tMax = Vector3(
        (boxMax.x - rayInitialPosition.x) / rayDirection.x,
        (boxMax.y - rayInitialPosition.y) / rayDirection.y,
        (boxMax.z - rayInitialPosition.z) / rayDirection.z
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

    if (tNear <= tFar) {
        if (closestGameObject.first == nullptr) closestGameObject = std::make_pair(object, tNear);
        else if (tNear < closestGameObject.second) closestGameObject = std::make_pair(object, tNear);
    }
}
#pragma once

#include "Component.h"
#include "Camera/Camera.h"

#include <glm/glm.hpp>

class CameraComponent : public Component
{
public:
    Camera camera;

    void SetAspectRatio(float a) { camera.SetAspectRatio(a); }

    glm::mat4 GetProjectionMatrix() const { return camera.GetProjectionMatrix(); }
    glm::mat4 GetViewMatrix() const; // Gets the world matrix
};
#include "CameraComponent.h"
#include "GameObjects/GameObject.h"

glm::mat4 CameraComponent::GetViewMatrix() const
{
    return Camera::ViewFromTransform(owner->transform.GetWorldMatrix());
}
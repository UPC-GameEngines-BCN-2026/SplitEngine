#include "CameraComponent.h"
#include "GameObject/GameObject.h"

glm::mat4 CameraComponent::GetViewMatrix() const
{
    return Camera::ViewFromTransform(GetGameObject()->transform->GetWorldMatrix());
}

void CameraComponent::Init()
{
}

void CameraComponent::Start()
{
}

void CameraComponent::PreUpdate(float dt)
{
}

void CameraComponent::Update(float dt)
{
}

void CameraComponent::PostUpdate(float dt)
{
}

void CameraComponent::Render(const glm::mat4& view, const glm::mat4& projection)
{
}

void CameraComponent::Destroy()
{
}

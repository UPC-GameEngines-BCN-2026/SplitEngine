#include "Transform.h"

#include <imgui.h>

std::string Transform::GetComponentTypeName()
{
    return "Transform";
}

void Transform::DrawInspectorFields()
{
	ImGui::InputFloat3("Position", &position.x);
	ImGui::InputFloat3("Rotation", &rotation.x);
	ImGui::InputFloat3("Scale", &scale.x);
}

glm::mat4 Transform::GetLocalMatrix() const
{
    glm::mat4 Tranlate  = glm::translate(glm::mat4(1.0f), position);
    glm::mat4 Rotate    = glm::mat4_cast(glm::quat(glm::radians(rotation)));
    glm::mat4 Scale     = glm::scale(glm::mat4(1.0f), scale);

    return Tranlate * Rotate * Scale;
}

glm::mat4 Transform::GetWorldMatrix() const
{
    glm::mat4 local = GetLocalMatrix();
    return parent ? parent->GetWorldMatrix() * local : local;
}
#include "Transform.h"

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
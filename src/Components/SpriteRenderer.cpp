#include "SpriteRenderer.h"
#include <PrintLog/Log.h>
#include <Vectors/Vector2.h>

#include <glad/glad.h>

#include "Component/ComponentRegistry.h"

REGISTER_COMPONENT_WITH_NAME(SpriteRenderer, Sprite Renderer);

SpriteRenderer::SpriteRenderer()
{

}

void SpriteRenderer::Init()
{
}

void SpriteRenderer::Start()
{
    
}

void SpriteRenderer::PreUpdate(float dt)
{
}

void SpriteRenderer::Update(float dt)
{

}

void SpriteRenderer::PostUpdate(float dt)
{
}

void SpriteRenderer::Render(const glm::mat4& view, const glm::mat4& projection)
{
}

void SpriteRenderer::Destroy()
{
}
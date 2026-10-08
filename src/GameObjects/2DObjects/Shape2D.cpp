#include "Shape2D.h"
#include "GameObject/GameObject.h"
#include <Components/SpriteRenderer.h>
#include <Windows/Config.h>

Shape2D::Shape2D()
{
	name = "Square";
}

void Shape2D::CreateShape2D(const std::string& fileName)
{
    transform->position = { 0.0f, 0.0f, 0.0f };
    AddComponent<SpriteRenderer>();
    auto& spriteRenderer = GetComponent<SpriteRenderer>();
    spriteRenderer->space = Space::World;
    spriteRenderer->shaderProgram = Config::spriteShaderProgram;
    spriteRenderer->sprite.Load("Assets/Sprites/" + fileName + ".png");
}
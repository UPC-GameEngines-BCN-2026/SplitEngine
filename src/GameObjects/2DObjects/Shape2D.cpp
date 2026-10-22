#include "Shape2D.h"
#include "GameObject/GameObject.h"
#include <Components/SpriteRenderer.h>
#include <Windows/Config.h>

void Shape2D::CreateShape2D(const std::string& fileName)
{
    name = fileName;

    AddComponent<SpriteRenderer>();
    auto& spriteRenderer = GetComponent<SpriteRenderer>();
    spriteRenderer->sprite.Load("Assets/Sprites/" + fileName + ".png");
    Start();
}
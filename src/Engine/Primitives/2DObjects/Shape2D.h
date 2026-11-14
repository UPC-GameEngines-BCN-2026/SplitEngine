#pragma once
#include "GameObject/GameObject.h"
#include "Components/MeshRenderer.h"
#include <string>

class Shape2D : public GameObject
{
public:
	void CreateShape2D(const std::string& fileName = "Square");
};
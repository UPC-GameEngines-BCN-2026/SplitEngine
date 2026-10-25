#pragma once
#include "Engine/GameObject/GameObject.h"
#include "Engine/Components/MeshRenderer.h"
#include <string>

class Shape2D : public GameObject
{
public:
	void CreateShape2D(const std::string& fileName = "Square");
};
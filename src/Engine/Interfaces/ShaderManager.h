#pragma once

#include "ResourceManager.h"

// Loads SDL, creates the window & loads opengl
class ShaderManager : public ResourceManager
{
	void Init() override;
	void Destroy() override;
};
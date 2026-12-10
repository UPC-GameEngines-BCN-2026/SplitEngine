#pragma once

#include "AssetManager.h"

// Loads SDL, creates the window & loads opengl
class ShaderManager : public AssetManager
{
	void Init() override;
	void Destroy() override;
};
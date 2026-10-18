#pragma once

#include <Interfaces/Module.h>

// Loads SDL, creates the window & loads opengl
class ResourceModule : public Module
{
public:
	bool Init() override;
	void Destroy() override;
};
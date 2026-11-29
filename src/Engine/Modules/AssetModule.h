#pragma once

#include "ResourceManager.h"

class AssetModule : public ResourceManager
{
	void Init() override;
	void Destroy() override;
};
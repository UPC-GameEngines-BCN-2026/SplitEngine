#pragma once

#include "Meta.h"

class ModelMeta : public Meta
{
public:
	ModelMeta() : Meta(ResourceType::MODEL) {}
	ModelMeta(UID id) : Meta(id, ResourceType::MODEL) {}
};
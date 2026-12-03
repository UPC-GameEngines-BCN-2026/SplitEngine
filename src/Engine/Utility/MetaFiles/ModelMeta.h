#pragma once

#include "Meta.h"

class ModelMeta : public Meta
{
public:
	ModelMeta() : Meta(ResourceType::MODEL) {}
	ModelMeta(UID id) : Meta(id, ResourceType::MODEL) {}
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ModelMeta, m_type, m_guid, m_assetPath, m_version, m_sourceSize, m_sourceTime/*, add the rest of fields of this child class*/);
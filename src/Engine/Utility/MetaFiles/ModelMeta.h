#pragma once

#include "Meta.h"

namespace Engine
{
	class ModelMeta : public Meta
	{
	public:
		ModelMeta() : Meta(ResourceType::MODEL) {}
		ModelMeta(UID id) : Meta(id, ResourceType::MODEL) {}

		void DrawInspector() override;

		// Transform
		float scale = 1.0f;
		bool  centerPivots = true;
		bool  flipUVs = true;

		// Geometry
		bool  calcTangents = true;
		bool  generateNormals = false;
		bool  smoothNormals = true;
		bool  joinIdenticalVertices = true;
		bool  mergeMeshes = false;

		// Materials
		bool  importMaterials = true;

		std::vector<UID> meshesId;
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ModelMeta, m_type, m_guid, meshesId, m_assetPath, m_version, m_sourceSize, m_sourceTime, scale, centerPivots, flipUVs, calcTangents, generateNormals, smoothNormals, joinIdenticalVertices, mergeMeshes, importMaterials);
}
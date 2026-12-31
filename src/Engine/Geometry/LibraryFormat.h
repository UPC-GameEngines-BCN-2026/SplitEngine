#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
#include <Geometry/Vertex.h>
#include <Geometry/ModelNode.h>
#include <Utility/ID.h>
#include <Utility/Json.h>

namespace Engine
{
	struct lMesh { std::string mesh = ""; std::string material = ""; };

	struct lModel
	{
		int version = 1;
		std::string name = "";
		std::vector<lMesh> meshes;
		ModelNode node;
	};

	struct MeshHeader
	{
		char identifier[4] = { 'L', 'M', 'S', 'H' };
		uint32_t version = 2;
		uint32_t vertexCount = 0;
		uint32_t indexCount = 0;
		int32_t materialIndex = 0;
		int32_t numberOfFaces = 0;
		uint32_t layoutType = 0;
		uint32_t nameLength = 0;
	};

	struct TextureHeader
	{
		char identifier[4] = { 'L', 'T', 'X', 'R' };
		uint32_t version = 1;
		uint16_t width = 0;
		uint16_t height = 0;
		uint8_t channels = 4;
		uint8_t wrap = 0;
		uint8_t filter = 0;
		uint8_t generateMipmaps = 1;
	};

	struct MeshData
	{
		std::vector<Vertex> vertices; std::vector<uint32_t> indices;
		int materialIndex = -1;
		int numberOfFaces = 0;
		std::string name;
		VertexLayoutType type = VertexLayoutType::Pos;
	};

	inline std::string MeshRelativePath(UID directoryId, UID meshId)
	{
		return (std::filesystem::path(std::to_string(directoryId)) / (std::to_string(meshId) + ".mesh")).generic_string();
	}

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(lMesh, mesh, material);
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(lModel, version, name, meshes, node);
}

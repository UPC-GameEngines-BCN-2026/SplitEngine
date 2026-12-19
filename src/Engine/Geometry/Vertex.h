#pragma once
#include <cstddef>
#include <vector>
#include <Math/Vector3.h>
#include <Math/Vector2.h>

namespace Engine
{
	enum class VertexLayoutType
	{
		Pos,
		PosN,
		PosNUV
	};

	struct VertexAttribute
	{
		unsigned int index;
		unsigned int numComponents;
		size_t offset;
	};

	struct VertexLayout
	{
		VertexLayoutType type;
		std::vector<VertexAttribute> attributes;
		unsigned int stride;
	};

	struct Vertex
	{
		Vertex() = default;

		Vector3 position;
		Vector3 normal;
		Vector2 uv;
		Vector3 tangent;

		static inline VertexLayout MakeLayout(VertexLayoutType type)
		{
			VertexLayout layout{};
			layout.type = type;
			layout.stride = sizeof(Vertex);

			layout.attributes.push_back({ 0, 3, offsetof(Vertex, position) });

			if (type == VertexLayoutType::PosN || type == VertexLayoutType::PosNUV)
				layout.attributes.push_back({ 1, 3, offsetof(Vertex, normal) });

			if (type == VertexLayoutType::PosNUV)
			{
				layout.attributes.push_back({ 2, 2, offsetof(Vertex, uv) });
				layout.attributes.push_back({ 3, 3, offsetof(Vertex, tangent) });
			}

			return layout;
		}
	};
}
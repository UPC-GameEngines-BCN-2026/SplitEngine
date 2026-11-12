#pragma once
#include <cstddef>
#include <vector>
#include <Math/Vector3.h>
#include <Math/Vector2.h>

struct Vertex
{
	Vertex() = default;

	Vector3 position;
	Vector3 normal;
	Vector2 uv;
	Vector3 tangent;
};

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
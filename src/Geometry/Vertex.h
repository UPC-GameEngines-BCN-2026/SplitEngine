#pragma once
#include <vector>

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
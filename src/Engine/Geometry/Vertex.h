#pragma once
#include <cstddef>
#include <vector>
#include <Engine/Math/Vector3.h>
#include <Engine/Math/Vector2.h>

struct Vertex
{
	Vertex() = default;

	Vector3 position;
	Vector3 normal;
	Vector2 uv;
	Vector3 tangent;
};
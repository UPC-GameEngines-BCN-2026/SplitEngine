#pragma once
#include <vector>
#include "Math/Vector3.h"

class AABB
{
public:
    AABB() {};
    std::vector<Vector3> GetVertices() const {return vertices;}
	std::vector<uint32_t> GetIndices() const { return indices; }
    void SetVertices(std::vector<Vector3> _vertices)  { vertices = _vertices; }
	void SetIndices(std::vector<uint32_t> _indices)  {  indices = _indices; }
	Vector3 GetMin() { return vertices[0]; }
	Vector3 GetMax() { return vertices[6]; }


private:
    std::vector<Vector3> vertices = std::vector<Vector3>(8);
    std::vector<uint32_t> indices =
	{
		// Top face
		2, 3, 6,
		7, 6, 3,
		// Bottom face
		0, 1, 5,
		5, 4, 0,
		// Left face
		0, 4, 7,
		7, 3, 0,
		// Right face
		5, 1, 6,
		2, 6, 1,
		// Back face
		1, 0, 2,
		3, 2, 0,
		// Front face
		4, 5, 6,
		6, 7, 4,
	};
};
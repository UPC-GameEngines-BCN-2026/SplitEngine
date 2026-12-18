#pragma once
#include <vector>
#include "Math/Vector3.h"

namespace Engine
{
	class AABB
	{
	public:
		AABB() {};
		std::vector<Vector3> GetVertices() const { return vertices; }
		std::vector<uint32_t> GetIndices() const { return indices; }
		void SetVertices(std::vector<Vector3> _vertices) { vertices = _vertices; }
		void SetIndices(std::vector<uint32_t> _indices) { indices = _indices; }
		Vector3 SearchMin() const {
			return Vector3(
				std::min({ vertices[0].x, vertices[1].x, vertices[2].x, vertices[3].x,vertices[4].x }),
				std::min({ vertices[0].y, vertices[1].y, vertices[2].y, vertices[3].y,vertices[4].y }),
				std::min({ vertices[0].z, vertices[1].z, vertices[2].z, vertices[3].z,vertices[4].z }));
		}
		Vector3 SearchMax() const {
			return Vector3(
				std::max({ vertices[0].x, vertices[1].x, vertices[2].x, vertices[3].x,vertices[4].x }),
				std::max({ vertices[0].y, vertices[1].y, vertices[2].y, vertices[3].y,vertices[4].y }),
				std::max({ vertices[0].z, vertices[1].z, vertices[2].z, vertices[3].z,vertices[4].z }));
		}
		Vector3 GetMin() const { return vertices[0]; }
		Vector3 GetMax() const { return vertices[6]; }
		bool isInside(Vector3 min, Vector3 max) {
			Vector3 currentMax = SearchMax();
			Vector3 currentMin = SearchMin();
			if (min.x > currentMax.x || min.y > currentMax.y || min.z > currentMax.z || max.x < currentMin.x || max.y < currentMin.y || max.z < currentMin.z) return false;
			else return true;
		}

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
}
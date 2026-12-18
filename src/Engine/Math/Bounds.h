#pragma once
#include <algorithm>
#include <Math/Vector3.h>

namespace Engine
{
	struct Bounds
	{
		Vector3 min, max;
		bool valid = false;

		void Encapsulate(const Vector3& p)
		{
			if (!valid) { min = max = p; valid = true; return; }
			min = Vector3(std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z));
			max = Vector3(std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z));
		}
		void Encapsulate(const Bounds& b)
		{
			if (!b.valid) return;
			Encapsulate(b.min);
			Encapsulate(b.max);
		}

		Vector3 Center()  const { return (min + max) * 0.5f; }
		Vector3 Extents() const { return (max - min) * 0.5f; }
		Vector3 GetCorner(int i) const
		{
			return Vector3((i & 1) ? max.x : min.x, (i & 2) ? max.y : min.y, (i & 4) ? max.z : min.z);
		}
	};
}
#pragma once
#include <string>
#include <Math/Matrix4x4.h>
#include <vector>

namespace Engine
{
	// Says where is every part of the object
	struct ModelNode
	{
		std::string name;
		Matrix4x4 transform;
		std::vector<int> meshIndices;
		std::vector<ModelNode> children;
	};
}
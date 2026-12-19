#pragma once

namespace Engine
{
	class AssetManager
	{
	public:
		virtual void Init() {};
		virtual void Update(float dt) {};
		virtual void Destroy() {};
	};
}
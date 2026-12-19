#pragma once

#include <Modules/Module.h>
#include "MaterialManager.h"
#include "ShaderManager.h"

#include <list>

namespace Engine
{
	class ResourceModule : public Module
	{
	public:
		ResourceModule();
		template<typename T, typename... Args>
		std::shared_ptr<T> AddResourceModule(Args&&... args)
		{
			auto resource = std::make_shared<T>(std::forward<Args>(args)...);
			resourcesList.push_back(resource);
			return resource;
		}

		bool Init() override;
		void Update(float dt) override;
		void Destroy() override;

	private:
		ResourceModule(const ResourceModule&) = delete;
		ResourceModule& operator=(const ResourceModule&) = delete;

	public:
		std::shared_ptr<ShaderManager> shaderManager;
		std::shared_ptr<MaterialManager> materialManager;

	private:
		std::list<std::shared_ptr<AssetManager>> resourcesList;
	};
}
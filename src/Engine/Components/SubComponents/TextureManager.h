#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "Texture.h"

namespace Engine
{
	class TextureManager
	{
	public:
		static void LoadTexture(std::shared_ptr<Texture> texture, const std::string& path, const TextureMeta& settings = {})
		{
			texture->Load(path, settings);
		}

		static std::shared_ptr<Texture> Get(const std::string& path, const TextureMeta& settings = {})
		{
			auto it = map.find(path);
			if (it != map.end()) return it->second;

			std::shared_ptr<Texture> texture = std::make_shared<Texture>(fs::path(path).stem().string(), path);
			if (!texture->Load(path, settings)) return nullptr;

			return map[path] = texture;
		}

		static void Clear() { map.clear(); }

	private:
		static inline std::unordered_map<std::string, std::shared_ptr<Texture>> map;
	};
}
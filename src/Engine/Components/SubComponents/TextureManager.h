#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "Texture.h"

class TextureManager
{
public:
	static std::shared_ptr<Texture> Get(const std::string& path, const TextureSettings& settings = {})
	{
		auto it = map.find(path);
		if (it != map.end()) return it->second;

		std::shared_ptr<Texture> texture = std::make_shared<Texture>();
		if (!texture->Load(path, settings)) return nullptr;

		return map[path] = texture;
	}

	static void Clear() { map.clear(); }

private:
	static inline std::unordered_map<std::string, std::shared_ptr<Texture>> map;
};
#pragma once
#include <string>
#include <memory>
#include "Texture.h"

class Sprite
{
public:
	bool Load(const std::string& path, const TextureSettings& settings = {});
	void Destroy();

	bool IsValid() const { return texture && texture->IsValid(); }
	int GetWidth() const { return texture ? texture->width : 0; }
	int GetHeight() const { return texture ? texture->height : 0; }

	void SetPath(const std::string& path);

public:
	std::shared_ptr<Texture> texture = nullptr;
	TextureSettings settings = {};

private:
	std::string path;
};
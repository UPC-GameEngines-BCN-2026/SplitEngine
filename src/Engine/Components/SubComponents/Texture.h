#pragma once
#include <string>
#include <glad/glad.h>
#include "Resources/Resource.h"
#include "Utility/FileSystem.h"
#include <unordered_set>

class Texture : public Resource
{
public:
	Texture(std::string name, std::string path) : Resource(name, path) {}
	//Texture(const Texture&) = delete; // Value access needed for import logic on FileManagerWindow.cpp
	Texture& operator=(const Texture&) = delete;
	
	void Release() override;
	void UpdateFrom(const Texture& other);

	bool Load(const std::string& path, const TextureMeta& settings = {});
	bool LoadRaw(int width, int height, unsigned char channels, const unsigned char* data);
	void Destroy();

	void Bind(unsigned int unit = 0) const;
	static void Unbind(unsigned int unit = 0);

	bool IsValid() const { return id != 0; }
	GLuint GetID() const { return id; }

public:
	GLuint id = 0;
	int width = 0;
	int height = 0;
	unsigned char channels = 4;
	const static std::unordered_set<fs::path> textureExtensions;
};
#pragma once
#include <string>
#include <glad/glad.h>
#include "Resources/Resource.h"

enum class TextureFilter
{
	Linear,
	Nearest
};

enum class TextureWrap
{
	Clamp,
	Repeat
};

struct TextureSettings
{
	TextureFilter Filter = TextureFilter::Linear;
	TextureWrap Wrap = TextureWrap::Clamp;

	bool generateMipmaps = false;
	bool flipVertical = false;
	bool flipHorizontal = false;
};

class Texture
{
public:
	Texture() = default;
	//Texture(const Texture&) = delete; // Value access needed for import logic on FileManagerWindow.cpp
	Texture& operator=(const Texture&) = delete;

	bool Load(const std::string& path, const TextureSettings& settings = {});
	bool LoadRaw(int width, int height, unsigned char channels, const unsigned char* data);
	void Destroy();

	void Bind(unsigned int unit = 0) const;
	static void Unbind(unsigned int unit = 0);

	bool IsValid() const { return id != 0; }
	GLuint GetID() const { return id; }

public:
	GLuint id = 0;
	std::string path;
	int width = 0;
	int height = 0;
	unsigned char channels = 4;
};
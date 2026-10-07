#pragma once
#include <memory>
#include <Components/SubComponents/Texture.h>
#include <Components/SubComponents/TextureManager.h>
#include <Utility/Color.h>

enum class TextureType
{
	Diffuse,
	Normal,
	Metallic,
	Roughness,
	Ambient,
	Emissive
};

struct TextureSlot
{
	std::string path;
	std::shared_ptr<Texture> texture;

	void SetPath(const std::string& path)
	{
		this->path = path;
		texture = path.empty() ? nullptr : TextureManager::Get(path);
	}
};

class Material
{
public:
	TextureSlot& Slot(TextureType type) { return textures[(int)type]; }

	void Bind(GLint location[6], GLint hasTexture[6], GLint bColor) const;

public:
	std::string name;
	TextureSlot textures[6];
	Color baseColor = Color::lightGray;
};
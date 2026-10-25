#pragma once
#include <memory>
#include <array>
#include <string>
#include <Engine/Components/SubComponents/Texture.h>
#include <Engine/Components/SubComponents/TextureManager.h>
#include "Engine/Component/ComponentRegistry.h"
#include <Engine/Utility/Color.h>
#include "Editor/Widgets/AssetSelector.h"
#include <Engine/Utility/Json.h>

enum class TextureType
{
	Diffuse,
	Normal,
	Metallic,
	Roughness,
	Ambient,
	Emissive,
	LENGTH
};

constexpr int TextureTypeLength = (int)TextureType::LENGTH;

struct TextureSlot
{
	TextureSlot() = default;

	std::string path;
	std::shared_ptr<Texture> texture;

	void SetPath(const std::string& newPath);
};

// Saves the location of the uniforms
struct MaterialUniforms
{
	std::array<GLint, TextureTypeLength> sampler;
	std::array<GLint, TextureTypeLength> hasTexture;
	GLint baseColor = -1;

	MaterialUniforms() { sampler.fill(-1); hasTexture.fill(-1); }

	// Goes through the list of the names that has to coincide with the order of the enums & the names of gl
	void CacheUniforms(GLuint program);
};

class Material : public Component
{
public:
	Material();

	virtual void DrawInspectorFields() override;
	virtual bool Init() override;

	void AddSelector(const char* name, TextureType slot);
	void Bind(const MaterialUniforms& uniforms) const;

	void ToggleCheckersTexture(bool active);
	void ToggleTransparentTexture(bool empty);

	TextureSlot& Slot(TextureType type) { return textures[(int)type]; }

public:
	std::string name;
	TextureSlot textures[TextureTypeLength];
	Color baseColor = Color::lightGray;

private:
	const std::unordered_set<fs::path> textureExtensions = { ".png", ".jpg", ".jpeg", ".dds", ".tga", ".bmp"};
	bool drawCheckerTexture = false;
	std::string albedoPath;
	std::string checkerPath;
	std::string transparentPath;
};

inline void to_json(json& j, const Material& material)
{
	j = json
	{ 
		{"name", material.name},
		{"baseColor", material.baseColor}
	};

	json mj = json::object();
	for (int i = 0; i < TextureTypeLength; ++i)
		if (!material.textures[i].path.empty())
			mj[std::to_string(i)] = material.textures->path;

	j["textures"] = mj;
}

inline void from_json(const json& j, Material& material)
{
	material.name = j["name"];
}

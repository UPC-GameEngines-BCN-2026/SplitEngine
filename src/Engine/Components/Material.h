#pragma once
#include <memory>
#include <array>
#include <string>
#include <Components/SubComponents/Texture.h>
#include <Components/SubComponents/TextureManager.h>
#include "Component/ComponentRegistry.h"
#include <Utility/Color.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include <Utility/Json.h>
#include <Utility/IAsset.h>
#include <Interfaces/MaterialManager.h>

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

	void SetTexture(std::shared_ptr<Texture> texture);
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

class Material : public Component, public IAsset
{
public:
	Material();
	Material(std::string name);

	void DrawInspectorFields() override;
	bool Init() override;

	void DrawInspector() override { DrawInspectorFields(); }
	void Save() override { MaterialManager::Get().SaveMaterial(*this, assetPath); }

	void AddSelector(const char* name, TextureType slot);
	void Bind(const MaterialUniforms& uniforms) const;

	void ToggleCheckersTexture(bool active);
	void ToggleTransparentTexture(bool empty);

	void Destroy() override;

	TextureSlot& Slot(TextureType type) { return textures[(int)type]; }

public:
	std::string name;
	TextureSlot textures[TextureTypeLength];
	Color baseColor = Color::white;
	std::string shader;
	float metallic = 0.f;
	float roughness = 0.6f;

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
		{"id", material.GetId()},
		{"name", material.name},
		{"baseColor", material.baseColor}
	};

	json mj = json::object();
	for (int i = 0; i < TextureTypeLength; ++i)
		if (!material.textures[i].path.empty())
			mj[std::to_string(i)] = material.textures[i].path;

	j["textures"] = mj;
}

inline void from_json(const json& j, Material& material)
{
	material.SetID(j["id"]);
	material.name = j["name"];
	material.baseColor = j["baseColor"];

	if (j.contains("textures"))
		for (auto& [i, path] : j["textures"].items())
			material.textures[std::stoi(i)].SetPath(path);
}

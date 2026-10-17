#pragma once
#include <memory>
#include <array>
#include <string>
#include <Components/SubComponents/Texture.h>
#include <Components/SubComponents/TextureManager.h>
#include "Component/ComponentRegistry.h"
#include <Utility/Color.h>
#include "Widgets/AssetSelector.h"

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
	void AddSelector(const char* name, TextureType slot);

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) override;
	virtual void Destroy() override;

	TextureSlot& Slot(TextureType type) { return textures[(int)type]; }

	void Bind(const MaterialUniforms& uniforms) const;

public:
	std::string name;
	TextureSlot textures[TextureTypeLength];
	Color baseColor = Color::lightGray;

private:
	const std::unordered_set<fs::path> textureExtensions = { ".png", ".jpg", ".jpeg", ".dds", ".tga", ".bmp"};
	bool drawCheckerTexture = false;
	std::string albedoPath;
	std::string checkerPath;
};
#pragma once

#include "Component/Component.h"
#include "Utility/Color.h"
#include "SubComponents/Sprite.h"
#include "Math/Vector2.h"
#include <Math/Vector4.h>
#include <Utility/Json.h>

enum class Space { World, Screen };

class SpriteRenderer : public Component
{
public:
	SpriteRenderer();

	virtual bool Init() override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum = nullptr) override;
	virtual void Enable() override { active = true; }
	virtual void Disable() override { active = false; }
	virtual void Destroy() override;

	void DrawInspectorFields() override;

public:
	Space space = Space::World;

	Sprite sprite;
	Vector4 uvRect{ 0,0,1,1 }; // For an Sprite Sheet

	Color color = Color::white;
	int sortingOrder = 0;

private:
	int r = 0;
	int g = 0;
	int b = 0;
	int a = 0;
};

inline void to_json(json& j, const SpriteRenderer& spriteRenderer)
{
	j = json
	{
		{"space", spriteRenderer.space},
		{"texturePath", spriteRenderer.sprite.texture->path},
		{"uvRect", spriteRenderer.uvRect},
		{"color", spriteRenderer.color},
		{"sortingOrder", spriteRenderer.sortingOrder},

		{"filter", spriteRenderer.sprite.settings.Filter},
		{"wrap", spriteRenderer.sprite.settings.Wrap},
		{"generateMipmaps", spriteRenderer.sprite.settings.generateMipmaps},
		{"flipHorizontal", spriteRenderer.sprite.settings.flipHorizontal},
		{"flipVertical", spriteRenderer.sprite.settings.flipVertical}
	};
}

inline void from_json(const json& j, SpriteRenderer& spriteRenderer)
{
	TextureSettings settings;
	settings.Filter = j["filter"];
	settings.Wrap = j["wrap"];
	settings.generateMipmaps = j["generateMipmaps"];
	settings.flipHorizontal = j["flipHorizontal"];
	settings.flipVertical = j["flipVertical"];

	spriteRenderer.sprite.Load(j["texturePath"], settings);
	spriteRenderer.color = j["color"];
	spriteRenderer.space = j["space"];
	spriteRenderer.uvRect = j["uvRect"];
	spriteRenderer.sortingOrder = j["sortingOrder"];
}
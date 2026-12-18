#pragma once

#include "Component/Component.h"
#include "Utility/Color.h"
#include "SubComponents/Sprite.h"
#include "Math/Vector2.h"
#include <Math/Vector4.h>
#include <Utility/Json.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include <Math/Bounds.h>

namespace Engine
{
	class SpriteRenderer : public Component
	{
	public:
		SpriteRenderer();

		void DrawInspectorFields() override;

		virtual bool Init() override;
		virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum = nullptr) override;
		virtual void Enable() override { active = true; }
		virtual void Disable() override { active = false; }
		virtual void Destroy() override;

		void OnDrawGizmos() override;

		Vector2 GetHalfExtents() const;
		bool IntersectsRay(const Vector3& origin, const Vector3& dir, float& t) const;

		bool HasAABB() const { return hasAABB; }
		const AABB& GetAABB() const { return aabb; }

		void CreateAABB();
		Bounds GetWorldBounds() const;
		void UpdateAABB() { CreateAABB(); }
		bool DrawsAABB() const { return drawAABB; }

	private:
		Bounds ComputeBounds() const;

	public:
		Sprite sprite;
		Vector4 uvRect{ 0,0,1,1 };

		float pixelsPerUnit = 256.0f;
		Color color = Color::white;
		int sortingOrder = 0;

		AssetSelector textureSelector;

	private:
		AABB aabb;
		bool hasAABB = false;
		bool drawAABB = false;

		int r = 255;
		int g = 255;
		int b = 255;
		int a = 255;
	};

	inline void to_json(json& j, const SpriteRenderer& spriteRenderer)
	{
		auto& texture = spriteRenderer.sprite.texture;

		j = json
		{
			{"texturePath", texture ? texture->GetPath() : ""},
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
		TextureMeta settings;
		settings.Filter = j["filter"];
		settings.Wrap = j["wrap"];
		settings.generateMipmaps = j["generateMipmaps"];
		settings.flipHorizontal = j["flipHorizontal"];
		settings.flipVertical = j["flipVertical"];

		spriteRenderer.sprite.Load(j["texturePath"], settings);
		spriteRenderer.color = j["color"];
		spriteRenderer.uvRect = j["uvRect"];
		spriteRenderer.sortingOrder = j["sortingOrder"];
	}
}
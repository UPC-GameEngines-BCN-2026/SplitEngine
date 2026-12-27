#pragma once
#include <memory>
#include <array>
#include <string>
#include <Components/SubComponents/Texture.h>
#include <Components/SubComponents/TextureManager.h>
#include <Utility/Color.h>
#include "Utility/AssetSelector.h"
#include <Utility/Json.h>
#include <Utility/IAsset.h>
#include <Modules/MaterialManager.h>

namespace Engine
{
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

	class Material : public IAsset
	{
	public:
		Material();
		Material(std::string name);

		void DrawInspector() override { DrawInspectorFields(); }
		bool DrawInspectorFields();
		void AddSelector(const char* name, TextureType slot);
		void Bind(const MaterialUniforms& uniforms) const;

		void UpdateFrom(const Material& other);
		void Save() override;
		bool Reload();
		void MarkDirty() { dirty = true; dirtyTimer = 0.f; }
		const std::string& SavedPath(int i) const { return (i == 0 && drawCheckerTexture) ? albedoPath : textures[i].path; }
		const std::string GetCheckerPath() const { return checkerPath; }

		void ToggleCheckersTexture(bool on);
		void ToggleTransparentTexture(bool empty);
		std::string GetTexturePath(TextureType type) const { return textures[(int)type].path; }
		TextureSlot& Slot(TextureType type) { return textures[(int)type]; }

		uint64_t GetId() const { return id; }
		void SetID(uint64_t newId) { id = newId; }

	public:
		std::string name;
		TextureSlot textures[TextureTypeLength];
		Color baseColor = Color::white;
		std::string shader;
		float metallic = 0.0f;
		float roughness = 0.6f;
		fs::file_time_type lastWrite{};

		bool  dirty = false;
		float dirtyTimer = 0.0f;

	private:
		uint64_t id = ID::GetID();
		AssetSelector albedoSelector;
		AssetSelector normalSelector;
		AssetSelector metallicSelector;
		AssetSelector roughnessSelector;
		AssetSelector ambientSelector;
		AssetSelector emissiveSelector;

	private:
		bool drawCheckerTexture = false;
		std::string albedoPath;
		std::string checkerPath;
		std::string transparentPath;
	};

	inline void to_json(json& j, const Material& m)
	{
		j = json
		{
			{"id", m.GetId()},
			{"name", m.name},
			{"baseColor", m.baseColor},
			{"metallic", m.metallic},
			{"roughness", m.roughness}
		};

		json mj = json::object();
		for (int i = 0; i < TextureTypeLength; ++i)
			if (!m.textures[i].path.empty()) mj[std::to_string(i)] = FileSystem::ToAssetsRelative(m.SavedPath(i));
		j["textures"] = mj;
	}

	inline void from_json(const json& j, Material& m)
	{
		m.SetID(j["id"]);
		m.name = j["name"];
		m.baseColor = j["baseColor"];
		m.metallic = j.value("metallic", 0.f);
		m.roughness = j.value("roughness", 0.6f);

		std::string paths[TextureTypeLength];
		if (j.contains("textures"))
			for (auto& [i, p] : j["textures"].items()) paths[std::stoi(i)] = FileSystem::FromAssetsRelative(p.get<std::string>());

		for (int i = 0; i < TextureTypeLength; ++i)
		{
			if (FileSystem::ToAssetsRelative(m.textures[i].path) == FileSystem::ToAssetsRelative(paths[i])) continue;

			if (FileSystem::ToAssetsRelative(paths[i]) == FileSystem::ToAssetsRelative(m.GetCheckerPath()))
				m.textures[0].SetPath(m.GetTexturePath(TextureType::Diffuse));
			else
				m.textures[i].SetPath(paths[i]);
		}
	}
}
#include "Material.h"
#include <imgui.h>
#include <PrintLog/Log.h>
#include "Resources/ResourceManager.h"

namespace Engine
{
	Material::Material()
	{
		name = "NewMaterial",
			checkerPath = "Assets/Meshes/Checker.png";
		transparentPath = "Assets/Meshes/transparent.png";
	}

	Material::Material(std::string name)
	{
		this->name = name,
			checkerPath = "Assets/Meshes/Checker.png";
		transparentPath = "Assets/Meshes/transparent.png";
	}

	bool Material::DrawInspectorFields()
	{
		bool changed = false;

		ImGui::SeparatorText(("Material Name: " + name).c_str());
		ImGui::Spacing();
		ImGui::Spacing();

		float colorArray[4] = { baseColor.r, baseColor.g, baseColor.b, baseColor.a };
		if (ImGui::ColorEdit4("Base color", colorArray)) {
			baseColor.r = colorArray[0];
			baseColor.g = colorArray[1];
			baseColor.b = colorArray[2];
			baseColor.a = colorArray[3];
			changed = true;
		}

		if (ImGui::DragFloat("Metallic", &metallic, 0.01f, 0.f, 1.f, "%.2f")) changed = true;
		if (ImGui::DragFloat("Roughness", &roughness, 0.01f, 0.f, 1.f, "%.2f")) changed = true;

		ImGui::SeparatorText("Textures");

		AddSelector("Albedo Map", TextureType::Diffuse);
		AddSelector("Normal Map", TextureType::Normal);
		AddSelector("Metallic Map", TextureType::Metallic);
		AddSelector("Roughness Map", TextureType::Roughness);
		AddSelector("Ambient Map", TextureType::Ambient);
		AddSelector("Emissive Map", TextureType::Emissive);

		if (ImGui::Checkbox("Activate Checkers Texture", &drawCheckerTexture))
			ToggleCheckersTexture(drawCheckerTexture);

		if (changed) Save();//MarkDirty();
		return changed;
	}

	void Material::AddSelector(const char* name, TextureType slot) {
		ImGui::Spacing();

		AssetSelector::AssetAction onSelect = [this, slot](fs::path p) {
			std::error_code ec;
			Slot(slot).SetPath(FileSystem::Relative(p, ec).string());
			if (slot == TextureType::Diffuse) albedoPath = FileSystem::Relative(p, ec).string();
			Save();
			};
		AssetSelector::AssetAction onDeselect = [this, slot](fs::path p) {
			Slot(slot).SetPath("");
			if (slot == TextureType::Diffuse) albedoPath = "";
			Save();
			};

		switch (slot)
		{
		case TextureType::Diffuse:
			albedoSelector.Show(name, Texture::textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));
			break;
		case TextureType::Normal:
			normalSelector.Show(name, Texture::textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));
			break;
		case TextureType::Metallic:
			metallicSelector.Show(name, Texture::textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));
			break;
		case TextureType::Roughness:
			roughnessSelector.Show(name, Texture::textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));
			break;
		case TextureType::Ambient:
			ambientSelector.Show(name, Texture::textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));
			break;
		case TextureType::Emissive:
			emissiveSelector.Show(name, Texture::textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));
			break;
		default:
			break;
		}

		ImGui::Spacing();
	}

	void TextureSlot::SetTexture(std::shared_ptr<Texture> texture)
	{
		this->texture = texture;
	}

	void TextureSlot::SetPath(const std::string& newPath)
	{
		path = newPath;

		if (path.empty())
		{
			texture = nullptr;
			return;
		}

		/*TextureMeta settings = Json::Load<TextureMeta>(FileSystem::GetMetaPath(path, std::error_code()).string().c_str());
		settings.Wrap = TextureWrap::Repeat;
		settings.generateMipmaps = true;*/

		texture = ResourceManager::Get().RequestResource<Texture>(Json::Load<TextureMeta>(FileSystem::GetMetaPath(path, std::error_code()).string().c_str()).m_guid);
	}

	void MaterialUniforms::CacheUniforms(GLuint program)
	{
		static const char* sampleNames[TextureTypeLength] =
		{
			"diffuseMap",
			"normalMap",
			"metallicMap",
			"roughnessMap",
			"ambientMap",
			"emissiveMap"
		};

		static const char* hasNames[TextureTypeLength] =
		{
			"hasDiffuse",
			"hasNormal",
			"hasMetallic",
			"hasRoughness",
			"hasAmbient",
			"hasEmissive"
		};

		for (int i = 0; i < TextureTypeLength; ++i)
		{
			sampler[i] = glGetUniformLocation(program, sampleNames[i]);
			hasTexture[i] = glGetUniformLocation(program, hasNames[i]);
		}

		baseColor = glGetUniformLocation(program, "baseColor");
	}

	void Material::Bind(const MaterialUniforms& uniforms) const
	{
		for (int i = 0; i < TextureTypeLength; ++i)
		{
			const std::shared_ptr<Texture>& texture = textures[i].texture;
			if (texture)
			{
				texture->Bind(i);
				glUniform1i(uniforms.sampler[i], i);
				glUniform1i(uniforms.hasTexture[i], 1);
			}

			else glUniform1i(uniforms.hasTexture[i], 0);
		}

		glUniform3f(uniforms.baseColor, baseColor.r, baseColor.g, baseColor.b);
	}

	void Material::UpdateFrom(const Material& other)
	{
		name = other.name;
		baseColor = other.baseColor;
		shader = other.shader;
		metallic = other.metallic;
		roughness = other.roughness;

		for (int i = 0; i < TextureTypeLength; ++i)
		{
			if (textures[i].path != other.textures[i].path)
				textures[i].SetPath(other.textures[i].path);
		}

		lastWrite = other.lastWrite;
		dirty = false;
		dirtyTimer = 0.0f;
		assetPath = other.assetPath;
	}

	void Material::Save()
	{
		MaterialManager::Get().SaveMaterial(*this, assetPath, true);
	}

	bool Material::Reload()
	{
		if (assetPath.empty()) return false;

		std::ifstream in(assetPath);
		json j = json::parse(in, nullptr, false);
		if (j.is_discarded()) return false;

		from_json(j, *this);
		drawCheckerTexture = false;
		albedoPath = textures[0].path;

		std::error_code ec;
		lastWrite = fs::last_write_time(assetPath, ec);
		return true;
	}

	void Material::ToggleCheckersTexture(bool on)
	{
		if (on)
		{
			if (textures[0].path != checkerPath) albedoPath = textures[0].path;
			textures[0].SetPath(checkerPath);
		}
		else textures[0].SetPath(albedoPath);
	}

	void Material::ToggleTransparentTexture(bool transparent)
	{
		textures[0].SetPath(transparent ? transparentPath : albedoPath); // transparency not implemented, just shows black texture
	}
}
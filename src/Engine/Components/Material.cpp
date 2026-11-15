#include "Material.h"
#include "Component/ComponentRegistry.h"
#include <imgui.h>
#include "MeshRenderer.h"

REGISTER_COMPONENT(Material);

Material::Material()
{
	name = "NewMaterial",
	typeId = GetTypeId<Material>();
	checkerPath = "Assets/Meshes/Checker.png";
	transparentPath = "Assets/Meshes/transparent.png";
}

Material::Material(std::string name)
{
	this->name = name,
	typeId = GetTypeId<Material>();
	checkerPath = "Assets/Meshes/Checker.png";
	transparentPath = "Assets/Meshes/transparent.png";
}

void Material::DrawInspectorFields()
{
	ImGui::SeparatorText(("Material Name: " + name).c_str());
	ImGui::Spacing();
	ImGui::Spacing();

	AddSelector("Albedo Map", TextureType::Diffuse);
	AddSelector("Normal Map", TextureType::Normal);
	AddSelector("Metallic Map", TextureType::Metallic);
	AddSelector("Roughness Map", TextureType::Roughness);
	AddSelector("Ambient Map", TextureType::Ambient);
	AddSelector("Emissive Map", TextureType::Emissive);

	/*
	if (textures[0].texture)
	{
		ImGui::SeparatorText("Albedo Map");
		ImGui::Text("Path: %s", textures[0].path.c_str());
		ImGui::Text("Size: %d/%d", textures[0].texture->width, textures[0].texture->height);
	}

	if (textures[1].texture)
	{
		ImGui::SeparatorText("Normal Map");
		ImGui::Text("Path: %s", textures[1].path.c_str());
		ImGui::Text("Size: %d/%d", textures[1].texture->width, textures[1].texture->height);
	}

	if (textures[2].texture)
	{
		ImGui::SeparatorText("Metallic Map");
		ImGui::Text("Path: %s", textures[2].path.c_str());
		ImGui::Text("Size: %d/%d", textures[2].texture->width, textures[2].texture->height);
	}

	if (textures[3].texture)
	{
		ImGui::SeparatorText("Roughness Map");
		ImGui::Text("Path: %s", textures[3].path.c_str());
		ImGui::Text("Size: %d/%d", textures[3].texture->width, textures[3].texture->height);
	}

	if (textures[4].texture)
	{
		ImGui::SeparatorText("Ambient Map");
		ImGui::Text("Path: %s", textures[4].path.c_str());
		ImGui::Text("Size: %d/%d", textures[4].texture->width, textures[4].texture->height);
	}

	if (textures[5].texture)
	{
		ImGui::SeparatorText("Emissive Map");
		ImGui::Text("Path: %s", textures[5].path.c_str());
		ImGui::Text("Size: %d/%d", textures[5].texture->width, textures[5].texture->height);
	}
	*/

	if (ImGui::Checkbox("Activate Checkers Texture", &drawCheckerTexture))
	{
		ToggleCheckersTexture(drawCheckerTexture);
	}
}

void Material::AddSelector(const char* name, TextureType slot) {
	ImGui::Separator();
	ImGui::Spacing();

	AssetSelector::AssetAction onSelect = [this, slot](fs::path p) {
		std::error_code ec;
		Slot(slot).SetPath(FileSystem::Relative(p, ec).string());
		if (slot == TextureType::Diffuse) albedoPath = FileSystem::Relative(p, ec).string();
	};

	AssetSelector::AssetAction onDeselect = [this, slot](fs::path p) {
		Slot(slot).SetPath("");
		if (slot == TextureType::Diffuse) albedoPath = "";
	};

	AssetSelector::Show(name, textureExtensions, onSelect, onDeselect, fs::path(Slot(slot).path));

	ImGui::Spacing();
}

bool Material::Init()
{
	albedoPath = textures[0].path;
	return true;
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

	TextureSettings settings;
	settings.Wrap = TextureWrap::Repeat;
	settings.generateMipmaps = true;

	texture = TextureManager::Get(path, settings);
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

void Material::ToggleCheckersTexture(bool checkers)
{
	textures[0].SetPath(checkers ? checkerPath : albedoPath);
}

void Material::ToggleTransparentTexture(bool transparent)
{
	textures[0].SetPath(transparent ? transparentPath : albedoPath); // transparency not implemented, just shows black texture
}

void Material::Destroy()
{
	std::shared_ptr<GameObject> parent = gameObject.lock();
	if (!parent) return;

	MeshRenderer* renderer = parent->TryGetComponent<MeshRenderer>();
	if (!renderer) return;

	for (int i = 0; i < renderer->meshes.size(); i++) {
		auto& mesh = renderer->meshes[i];
		if (mesh->GetMaterialIndex() != -1 && renderer->materials[mesh->GetMaterialIndex()]->GetId() == GetId()) {
			mesh->SetMaterialIndex(-1);
			mesh->materialPath = "";
		}
	}
		
	for (int i = 0; i < renderer->materials.size(); i++)
		if (renderer->materials[i]->GetId() == GetId())
			renderer->materials.erase(renderer->materials.begin() + i);
}
#include "Material.h"

void TextureSlot::SetPath(const std::string& newPath)
{
	path = newPath;

	if (path.empty())
	{
		texture = nullptr;
		return;
	}

	TextureSettings settings;
	settings.wrap = TextureWrap::Repeat;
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
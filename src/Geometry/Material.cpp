#include "Material.h"

void Material::Bind(GLint location[6], GLint hasTexture[6], GLint bColor) const
{
	for (int i = 0; i < 6; ++i)
	{
		const std::shared_ptr<Texture>& texture = textures[i].texture;
		if (texture)
		{
			texture->Bind(i);
			glUniform1i(location[i], i);
			glUniform1i(hasTexture[i], 1);
		}
		else glUniform1i(hasTexture[i], 0);
	}

	glUniform3f(bColor, baseColor.r, baseColor.g, baseColor.b);
}
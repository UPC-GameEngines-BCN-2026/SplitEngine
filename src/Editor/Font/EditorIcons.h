#pragma once

#include <glad/glad.h>
#include <Utility/FileSystem.h>

struct IconTexture
{
	GLuint textureId = 0;
	int width = 0;
	int height = 0;
};

class EditorIcons
{
public:
	static EditorIcons& Get()
	{
		static EditorIcons Instance;
		return Instance;
	}

	IconTexture GetIcon(const FileEntry& entry);
};
#pragma once
#include <glad/glad.h>
#include <string>

class Sprite
{
public:
	bool Load(const std::string& path);
	void Destroy();

	bool IsValid() const { return texture != 0; }

public:
	GLuint texture = 0;
	int width = 0;
	int height = 0;
	std::string path;
};
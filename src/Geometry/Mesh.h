#pragma once
#include <vector>
#include "Vertex.h"
#include <glad/glad.h>
#include "Utility/Json.h"

class Mesh
{
public:
	Mesh() = default;
	Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex = 0);
	~Mesh();

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	void Draw() const;

	int GetMaterialIndex() const { return materialIndex; }

private:
	void Upload();

private:
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;

	GLuint VAO = 0, VBO = 0, EBO = 0;

	int indexCount = 0;
	int materialIndex = 0;

	NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Mesh, vertices, indices, VAO, VBO, EBO, indexCount, materialIndex);
};
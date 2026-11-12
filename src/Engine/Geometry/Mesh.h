#pragma once
#include <vector>
#include "Vertex.h"
#include <glad/glad.h>
#include "Utility/Json.h"
#include "Component/Component.h"

struct AABB {
	std::vector<Vector3> vertices = std::vector<Vector3>(8);
	std::vector<uint32_t> indices = std::vector<uint32_t>(8);
};

class Mesh : public Component
{
public:
	Mesh() { typeId = GetTypeId<Mesh>(); }

	Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex = 0, int numberOfFaces = 0, std::string name = "Mesh", AABB aabb = {});
	~Mesh();

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	virtual void DrawInspectorFields() override;

	virtual bool Init() override;

	void Draw() const;
	void DrawBoundingBox() const;
	void DrawColor() const;
	void DrawNormals() const;
	void DrawWireframe() const;

	int GetMaterialIndex() const { return materialIndex; }

	bool drawNormalsVertices = false;
	bool drawNormalsTriangles = false;
	Vector3 pickingColor;

private:
	void Upload();

private:
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;

	AABB aabb;

	GLuint VAO = 0, VBO = 0, EBO = 0;
	GLuint VAOb = 0, VBOb = 0, EBOb = 0; //bounding box
	GLuint VAOc = 0, VBOc = 0, EBOc = 0; //color buffer

	std::string meshName;
	int indexCount = 0;
	int materialIndex = 0;
	int numberOfFaces;
	int bboxIndexCount = 0;
};

inline void to_json(json& j, const Mesh& mesh)
{

}

inline void from_json(const json& j, Mesh& mesh)
{

}

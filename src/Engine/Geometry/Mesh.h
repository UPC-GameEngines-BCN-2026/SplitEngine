#pragma once
#include <vector>
#include "Vertex.h"
#include <glad/glad.h>
#include "Engine/Utility/Json.h"
#include "Engine/Component/Component.h"

class Mesh : public Component
{
public:
	Mesh() { typeId = GetTypeId<Mesh>(); }

	Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex = 0, int numberOfFaces = 0, std::string name = "Mesh");
	~Mesh();

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	virtual void DrawInspectorFields() override;

	virtual bool Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) override;
	virtual void Destroy() override;

	void Draw() const;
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

	GLuint VAO = 0, VBO = 0, EBO = 0;
	GLuint VAOc = 0, VBOc = 0, EBOc = 0; //color buffer

	std::string meshName;
	int indexCount = 0;
	int materialIndex = 0;
	int numberOfFaces;
};

inline void to_json(json& j, const Mesh& mesh)
{

}

inline void from_json(const json& j, Mesh& mesh)
{

}
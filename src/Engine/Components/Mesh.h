#pragma once
#include <vector>
#include <Geometry/Vertex.h>
#include <glad/glad.h>
#include "Utility/Json.h"
#include "Utility/FileSystem.h"
#include "Component/Component.h"
#include "Utility/AABB.h"
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"

class Material;

class Mesh : public Component
{
public:
	Mesh() { typeId = GetTypeId<Mesh>(); }

	Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex = -1, int numberOfFaces = 0, std::string name = "Mesh", VertexLayoutType type = VertexLayoutType::Pos);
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

	const std::vector<Vertex>& GetVertices() const { return vertices; }
	const std::vector<uint32_t>& GetIndices() const { return indices; }

	const std::string& GetName() const { return meshName; }
	int GetNumberOfFaces() const { return numberOfFaces; }
	int GetMaterialIndex() const { return materialIndex; }
	VertexLayoutType GetLayoutType() const { return layoutType; }
	AABB GetAABB() const { return aabb; }
	void CreateAABB();
	void UpdateAABB();
	void UpdateAABBVBO();
	void SetMaterialIndex(int index) { materialIndex = index; }

	void AddMaterial(fs::path path);
	void AddMaterial(std::shared_ptr<Material> material);
	void DeleteMaterial();

	bool LoadFromLibrary();
	void SetData(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, VertexLayoutType type);

	bool drawNormalsVertices = false;
	bool drawNormalsTriangles = false;
	Vector3 pickingColor;
	std::string materialPath;
	std::string meshPath;

private:
	void Upload();

private:
	VertexLayout m_vertexLayout{};
	VertexLayoutType layoutType = VertexLayoutType::Pos;

	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;

	AABB aabb;

	GLuint VAO = 0, VBO = 0, EBO = 0;
	GLuint VAOb = 0, VBOb = 0, EBOb = 0; //bounding box
	GLuint VAOc = 0, VBOc = 0, EBOc = 0; //color buffer
	GLuint mapBuffer;

	std::string meshName;
	int indexCount = 0;
	int bboxIndexCount = 36;
	int materialIndex = -1;
	int numberOfFaces = 0;
	std::vector<Vector3> bbox;

	AssetSelector materialSelector;
};

inline void to_json(json& j, const Mesh& m)
{
	j = json{ {"id", m.GetId()}, {"meshPath", m.meshPath}, {"materialIndex", m.GetMaterialIndex()} };
}

inline void from_json(const json& j, Mesh& m)
{
	m.SetID(j["id"]);
	m.meshPath = j.value("meshPath", "");
	m.SetMaterialIndex(j.value("materialIndex", -1));
}
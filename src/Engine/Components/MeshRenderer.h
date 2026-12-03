#pragma once
#include "Component/Component.h"
#include "Math/Matrix4x4.h"
#include <Components/Mesh.h>
#include "SubComponents/Texture.h"
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <vector>
#include <Components/Material.h>
#include <Utility/Json.h>
#include <Interfaces/MaterialManager.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include <GameObject/GameObject.h>

struct RenderUniforms
{
	GLint modelViewProj = -1;
	GLint isOutline = -1;
	GLint brightness = -1;
	GLint ambientStrength = -1;
	MaterialUniforms material;

	GLint isTriangle = -1;
	GLint isVertex = -1;

	GLint pickingColor = -1;

	bool cached = false;

	void CacheUniforms(GLuint program)
	{
		modelViewProj = glGetUniformLocation(program, "modelViewProj");
		isOutline = glGetUniformLocation(program, "isOutline");
		brightness = glGetUniformLocation(program, "brightness");
		ambientStrength = glGetUniformLocation(program, "ambientStrength");
		isTriangle = glGetUniformLocation(program, "isTriangle");
		isVertex = glGetUniformLocation(program, "isVertex");
		pickingColor = glGetUniformLocation(program, "pickingColor");
		material.CacheUniforms(program);
		cached = true;
	}
};

class MeshRenderer : public Component
{
public:
	MeshRenderer();

	virtual void DrawInspectorFields() override;

	bool Init() override;

	void AddModel(const fs::path& path);
	void DeleteModel(const fs::path& path = "");

	uint64_t GetImportedRootId() const { return importedRoot ? importedRoot->GetId() : 0; }

	int  AddMaterial(const std::shared_ptr<Material>& m);
	void ReplaceMaterial(int slot, const std::shared_ptr<Material>& m);
	void AssignMaterialToAll(const std::shared_ptr<Material>& m);
	void AssignMaterialToMesh(Mesh& mesh, const std::shared_ptr<Material>& m);

	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum) override;
	void RenderColor();
	void RenderWireframe(const Matrix4x4& view, const Matrix4x4& projection);
	void RenderNormals(const Matrix4x4& view, const Matrix4x4& projection);
	void RenderBoundingBox(const Matrix4x4& view, const Matrix4x4& projection);
	void RenderOutline(const Matrix4x4& view, const Matrix4x4& projection);

	std::vector<std::shared_ptr<Mesh>> GetMeshes() const { return meshes; } 
	
	void UpdateAABB();
	std::vector<Vector3> GetAABBsMinMax() const;
	virtual void Destroy() override;

	void BindVAO();

private:
	std::shared_ptr<GameObject> importedRoot;

	AssetSelector modelSelector;
	bool drawNormalsVertices = false;
	bool drawNormalsTriangles = false;
	bool drawAABB = false;

public:
	fs::path modelPath = "";

	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;

	RenderUniforms primitiveUniforms;
	RenderUniforms meshUniforms;
	RenderUniforms normalUniforms;
	RenderUniforms colorUniforms;

	GLint textureLocation = -1;
	GLint hasTextureLocation = -1;

	std::vector<float> c; //color

	GLuint VAO = 0;
	GLuint VBO = 0;
	GLuint EBO = 0;

	GLint modelViewProjLocation = -1;
	GLint isOutlineLocation = -1;
	GLint brightnessLocation = -1;

	Matrix4x4 modelViewProj = Matrix4x4::identity;
	GLuint shaderProgram = 0;
	GLuint meshProgram = 0;
	GLuint normalsProgram = 0;
	GLuint colorProgram = 0;
	GLuint outlineProgram = 0;

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;

	Matrix4x4 modelMatrix;

	RenderUniforms& uniforms = meshUniforms;
	RenderUniforms& nUniforms = normalUniforms;
	RenderUniforms& cUniforms = colorUniforms;
	bool isModel;

	uint64_t importedRootId = 0;
};

inline void to_json(json& j, const MeshRenderer& r)
{
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	j["modelPath"] = r.modelPath.empty() ? "" : FileSystem::Relative(r.modelPath, ec, library).string();
	j["importedRoot"] = r.GetImportedRootId();
}

inline void from_json(const json& j, MeshRenderer& r)
{
	std::error_code ec;
	fs::path library = FileSystem::LibraryPath(ec);
	std::string relative = j.value("modelPath", "");
	r.modelPath = relative.empty() ? "" : (library / relative).string();
	r.importedRootId = j.value("importedRoot", 0ull);
}
#include "MeshRenderer.h"
#include "GameObject/GameObject.h"
#include <glm/gtc/type_ptr.hpp>
#include "Component/ComponentRegistry.h"
/*Engine should not include Editor classes*/ #include "../Editor/Windows/Config.h"
#include <PrintLog/Log.h>
#include <Geometry/ModelImporter.h>
#include <Resources/ResourceManager.h>
#include "MaterialComponent.h"
#include <Scene/SceneManager.h>
#include <Utility/MetaFiles/AssetMeta.h>
#include <array>

REGISTER_COMPONENT(MeshRenderer);

MeshRenderer::MeshRenderer() 
{
	typeId = GetTypeId<MeshRenderer>();

	shaderProgram = Config::shaderProgram;
	meshProgram = Config::meshShaderProgram;
	normalsProgram = Config::normalsShaderProgram;
	outlineProgram = Config::outlineShaderProgram;
	colorProgram = Config::colorShaderProgram;
}

void MeshRenderer::DrawInspectorFields()
{
	AssetSelector::AssetAction onSelectModel = [this](fs::path p) {
		AddModel(p);
	};

	AssetSelector::AssetAction onDeselectModel = [this](fs::path p) {
		DeleteModel(p);
	};

	modelSelector.Show("Model", { ".fbx" }, onSelectModel, onDeselectModel, modelPath, false);

	ImGui::Checkbox("Draw normals from vertices", &drawNormalsVertices);
	ImGui::Checkbox("Draw normals from triangles", &drawNormalsTriangles);
	ImGui::Checkbox("Draw AABB", &drawAABB);
}

bool MeshRenderer::Init()
{
	auto go = gameObject.lock();
	if (!go) return false;

	if (importedRootId != 0 && !importedRoot)
		importedRoot = SceneManager::GetActiveScene()->FindGameObjectById(importedRootId);

	if (meshes.empty())
		for (auto& [id, mesh] : go->GetComponents<Mesh>()) meshes.push_back(mesh);

	if (materials.empty())
		for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
		{
			if (mc->slot < 0) continue;
			if (mc->slot >= (int)materials.size()) materials.resize(mc->slot + 1);
			materials[mc->slot] = mc->asset;
		}
	return true;
}

void MeshRenderer::AddModel(const fs::path& path)
{
	DeleteModel();

	std::error_code ec;
	UID id = 0;
	fs::path meta = FileSystem::HasValidMetaFile(path, ec) ? FileSystem::GetMetaPath(path, ec) : FileSystem::AddMetaFile(path, ec);
	if (meta.empty()) return;
	id = Json::Load<Meta>(meta.string().c_str()).m_guid;
	if (id == 0) return;

	auto model = ResourceManager::Get().RequestResource<Model>(id);
	auto parent = gameObject.lock();
	if (!model || !parent) return;

	MaterialManager::Get().BindModelMaterials(model, MaterialManager::ModelMaterialsFolder(model->GetPath()));

	importedRoot = SceneManager::InstantiateNodeGameObject(model, model->node, parent);
	if (!importedRoot) return;

	importedRoot->Init();

	modelPath = path;
}

void MeshRenderer::DeleteModel(const fs::path& path)
{
	std::error_code ec;
	fs::path assetPath = path.empty() ? modelPath : path;
	if (!assetPath.empty() && FileSystem::HasValidMetaFile(assetPath, ec)) ResourceManager::Get().ReleaseResource(Json::Load<Meta>(FileSystem::GetMetaPath(assetPath, ec).string().c_str()).m_guid);
	if (importedRoot)
	{
		auto& root = std::move(importedRoot);
		auto owner = gameObject.lock();
		if (owner && !owner->IsPendingDestroy() && !owner->IsDestroyed()) GameObject::Delete(root);
	}

	meshes.clear();
	materials.clear();
	modelPath = "";
}


int MeshRenderer::AddMaterial(const std::shared_ptr<Material>& m)
{
	auto it = std::find(materials.begin(), materials.end(), m);
	if (it != materials.end()) return int(it - materials.begin());

	materials.push_back(m);
	const int slot = int(materials.size()) - 1;
	if (auto go = gameObject.lock()) go->AddComponent<MaterialComponent>(m, slot);
	return slot;
}



void MeshRenderer::ReplaceMaterial(int slot, const std::shared_ptr<Material>& m)
{
	if (slot < 0) return;
	if (slot >= (int)materials.size()) materials.resize(slot + 1);
	materials[slot] = m;

	if (auto go = gameObject.lock())
		for (auto& [id, mc] : go->GetComponents<MaterialComponent>())
			if (mc->slot == slot) mc->asset = m;
}

void MeshRenderer::AssignMaterialToAll(const std::shared_ptr<Material>& m)
{
	if (!m || meshes.empty()) return;

	if (materials.empty()) AddMaterial(m);
	for (int i = 0; i < (int)materials.size(); ++i) ReplaceMaterial(i, m);
	for (auto& mesh : meshes)
		if (mesh && mesh->GetMaterialIndex() < 0) mesh->SetMaterialIndex(0);
}

void MeshRenderer::AssignMaterialToMesh(Mesh& mesh, const std::shared_ptr<Material>& m)
{
	if (!m) return;
	mesh.SetMaterialIndex(AddMaterial(m));
	mesh.materialPath = m->GetPath().string();
}

void MeshRenderer::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum)
{
	if (!verticesList.empty()) BindVAO();
	isModel = !meshes.empty();
	const GLuint program = isModel ? meshProgram : shaderProgram;

	if (program == 0 || (!isModel && VAO == 0)) return;

	uniforms = isModel ? meshUniforms : primitiveUniforms;
	if (!uniforms.cached) uniforms.CacheUniforms(program);

	modelViewProj = projection * view * GetGameObject()->transform->GetWorldMatrix();

	//RenderColor(); For the picking in scene, not working yet

	glUseProgram(program);
	glUniformMatrix4fv(uniforms.modelViewProj, 1, GL_FALSE, modelViewProj.data());
	glUniform1f(uniforms.isOutline, 0);

	if (isModel)
	{
		static const Material fallback{};

		for (const std::shared_ptr<Mesh>& mesh : meshes)
		{
			if (!mesh) continue;
			//if (frustum && !frustum->IsInFrustum(mesh->GetAABB())) continue;

			const int index = mesh->GetMaterialIndex();
			const Material& material = (index >= 0 && index < materials.size() && materials[index]) ? *materials[index] : fallback;

			material.Bind(uniforms.material);
			mesh->Draw();
		}
		RenderNormals(view, projection);
		RenderBoundingBox(view, projection);
	}
	else
	{
		glBindVertexArray(VAO);
		glLineWidth(1);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);

		glBindVertexArray(0);
	}

}

void MeshRenderer::RenderColor() {
	//glUseProgram(colorProgram);
	//cUniforms = colorUniforms;
	//if (!cUniforms.cached) cUniforms.CacheUniforms(colorProgram);
	//glUniformMatrix4fv(cUniforms.modelViewProj, 1, GL_FALSE, modelViewProj.data());
	//for (const std::shared_ptr<Mesh>& mesh : meshes)
	//{
	//	Vector3 pickingColor = mesh->pickingColor;
	//	glUniform3f(cUniforms.pickingColor, pickingColor.x, pickingColor.y, pickingColor.z);
	//	mesh->DrawColor();
	//}
}

void MeshRenderer::RenderWireframe(const Matrix4x4& view, const Matrix4x4& projection) {
	isModel = !meshes.empty();
	const GLuint program = isModel ? meshProgram : shaderProgram;

	if (program == 0 || (!isModel && VAO == 0)) return;

	uniforms = isModel ? meshUniforms : primitiveUniforms;
	if (!uniforms.cached) uniforms.CacheUniforms(program);

	modelViewProj = projection * view * GetGameObject()->transform->GetWorldMatrix();

	glUseProgram(program);
	glUniformMatrix4fv(uniforms.modelViewProj, 1, GL_FALSE, modelViewProj.data());
	glUniform1f(uniforms.isOutline, 1);

	if (isModel) {
		static const Material fallback{};
		for (const std::shared_ptr<Mesh>& mesh : meshes)
		{
			mesh->DrawWireframe();
		}
	}
	else {
		glBindVertexArray(VAO);

		//glLineWidth(1);

		//glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
		//glStencilMask(0x00);

		glEnable(GL_POLYGON_OFFSET_LINE);
		glPolygonOffset(0, -1000);

		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);

		glBindVertexArray(0);
	}

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_POLYGON_OFFSET_LINE);
}

void MeshRenderer::RenderNormals(const Matrix4x4& view, const Matrix4x4& projection) {
	if (!drawNormalsTriangles && !drawNormalsVertices) return;
	
	isModel = !meshes.empty();

	if (normalsProgram == 0 || (!isModel && VAO == 0)) return;

	nUniforms = normalUniforms;
	if (!nUniforms.cached) nUniforms.CacheUniforms(normalsProgram);

	modelViewProj = projection * view * GetGameObject()->transform->GetWorldMatrix();

	glUseProgram(normalsProgram);
	glUniformMatrix4fv(nUniforms.modelViewProj, 1, GL_FALSE, modelViewProj.data());

	bool drawNormals = false;
	if (drawNormalsVertices) {
		drawNormals = true;
		glUniform1f(nUniforms.isVertex, 1);
	}
	else glUniform1f(nUniforms.isVertex, 0);
	if (drawNormalsTriangles) {
		drawNormals = true;
		glUniform1f(nUniforms.isTriangle, 1);
	}
	else glUniform1f(nUniforms.isTriangle, 0);
	
	if (isModel) {
		for (const std::shared_ptr<Mesh>& mesh : meshes)
		{
			mesh->DrawNormals();
		}
	}
	else {
		
	}
}

void MeshRenderer::RenderBoundingBox(const Matrix4x4& view, const Matrix4x4& projection) {
	if (!drawAABB) return;
	isModel = !meshes.empty();
	glUseProgram(colorProgram);
	cUniforms = colorUniforms;
	if (!cUniforms.cached) cUniforms.CacheUniforms(colorProgram);
	modelViewProj = projection * view;
	glUniformMatrix4fv(cUniforms.modelViewProj, 1, GL_FALSE, modelViewProj.data());
	glUniform3f(cUniforms.pickingColor, 0.8f, 0.8f, 0.6f);
	if (isModel) {
		static const Material fallback{};
		for (const std::shared_ptr<Mesh>& mesh : meshes)
		{
			mesh->DrawBoundingBox();
		}
	}
	else {

	}
}

void MeshRenderer::RenderOutline(const Matrix4x4& view, const Matrix4x4& projection) {
	isModel = !meshes.empty();
	glUseProgram(outlineProgram);
	cUniforms = colorUniforms;
	if (!cUniforms.cached) cUniforms.CacheUniforms(outlineProgram);

	modelViewProj = projection * view * GetGameObject()->transform->GetWorldMatrix() /** modelMatrix.Scale(Vector3(1.1f, 1.1f, 1.1f))*/;

	glUniformMatrix4fv(cUniforms.modelViewProj, 1, GL_FALSE, modelViewProj.data());
	glUniform3f(cUniforms.pickingColor, 0.2f, 0.9f, 0.7f);
	if (isModel) {
		static const Material fallback{};
		for (const std::shared_ptr<Mesh>& mesh : meshes)
		{
			mesh->DrawOutline();
		}
	}
	else {

	}
}

void MeshRenderer::UpdateAABB() {
	for (const std::shared_ptr<Mesh>& mesh : meshes)
	{
		mesh->UpdateAABB();
		mesh->UpdateAABBVBO();
	}
}


std::vector<Vector3> MeshRenderer::GetAABBsMinMax() const {
	std::vector<Vector3> AABBsVec;
	
	for (auto& mesh : meshes)
	{
		AABBsVec.push_back(mesh->GetAABB().GetMin());
		AABBsVec.push_back(mesh->GetAABB().GetMax());
	}
	return AABBsVec;
}

void MeshRenderer::BindVAO()
{
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);
	
	// Bind VAO and VBO
	glBindVertexArray(VAO);

	// Link GL_ARRAY_BUFFER to vertices data
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * verticesList.size(), verticesList.data(), GL_STATIC_DRAW);

	// Link GL_ELEMENT_ARRAY_BUFFER to indices data
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLint) * indicesList.size(), indicesList.data(), GL_STATIC_DRAW);

	// Define Vertex layout and set attribute index
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

	// Unlink VAO
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	// Enable depth test
	glEnable(GL_DEPTH_TEST);
	NUM_INDICES = (unsigned int)indicesList.size();
}

void MeshRenderer::Destroy()
{
	// Shaderprogram is shared so is not destroyed here
	if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
	if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
	if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }

	DeleteModel();
}
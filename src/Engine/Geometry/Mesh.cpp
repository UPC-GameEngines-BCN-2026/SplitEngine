#include "Mesh.h"
#include <PrintLog/Log.h>
#include <imgui.h>
#include "Component/ComponentRegistry.h"
#include <Input/Input.h>
/*Engine should not include Editor classes*/ #include "../Editor/Widgets/AssetSelector.h"
#include "ModelImporter.h"
#include "GameObject/GameObject.h"
#include "Components/MeshRenderer.h"
#include <Interfaces/MaterialManager.h>

REGISTER_COMPONENT(Mesh);

void Mesh::DrawInspectorFields()
{
	ImGui::SeparatorText("Mesh");

	/*
	AssetSelector::AssetAction onSelectMesh = [this](fs::path p) {
		auto& mesh = ModelImporter::DeserializeMesh(p.string());
		std::shared_ptr<MeshRenderer> renderer = nullptr;
		std::shared_ptr<GameObject> parent = gameObject.lock();
		if (!parent) return;

		renderer = parent->GetComponent<MeshRenderer>();
		if (!renderer) return;

		renderer->meshes.push_back(mesh);
		meshPath = p.string();
	};

	AssetSelector::AssetAction onDeselectMesh = [this](fs::path p) {
		std::shared_ptr<MeshRenderer> renderer = nullptr;
		std::shared_ptr<GameObject> parent = gameObject.lock();
		if (parent) renderer = parent->GetComponent<MeshRenderer>();
		if (renderer) {
			int index = -1;
			for (int i = 0; i < renderer->meshes.size(); i++) 
				if (renderer->meshes[i]->GetName() == meshName) 
					index = i;

			if (index >= 0 && index < renderer->materials.size())
				renderer->materials.erase(renderer->materials.begin() + index);
		}
		meshPath = "";
	};

	AssetSelector::Show("Mesh", { ".mesh" }, onSelectMesh, onDeselectMesh, fs::path(meshPath), false);
	*/

	ImGui::Text("Mesh name: %s", meshName.c_str());
	ImGui::Text("Number of vertices: %d", vertices.size());
	ImGui::Text("Number of indices: %d", indices.size());
	ImGui::Text("Number of faces: %d", numberOfFaces);
	ImGui::Checkbox("Draw normals from vertices", &drawNormalsVertices);
	ImGui::Checkbox("Draw normals from triangles", &drawNormalsTriangles);

	ImGui::SeparatorText("Material");

	fs::path current;
	if (auto go = gameObject.lock())
		if (auto* r = go->TryGetComponent<MeshRenderer>())
		{
			const int i = GetMaterialIndex();
			if (i >= 0 && i < (int)r->materials.size() && r->materials[i]) current = r->materials[i]->GetPath();
		}

	AssetSelector::AssetAction onSelectMat = [this](fs::path p) {
		auto material = MaterialManager::Get().LoadMaterialFromPath(p);
		auto parent = gameObject.lock();
		if (!material || !parent) return;
		if (auto* r = parent->TryGetComponent<MeshRenderer>()) r->AssignMaterialToMesh(*this, material);
		};
	AssetSelector::AssetAction onDeselectMat = [this](fs::path) {
		SetMaterialIndex(-1);
		materialPath = "";
		};

	//AssetSelector::AssetAction onSelectMat = [this](fs::path p) {
	//	auto& material = ModelImporter::DeserializeMaterial(p.string());
	//	std::shared_ptr<MeshRenderer> renderer = nullptr;
	//	std::shared_ptr<GameObject> parent = gameObject.lock();
	//	if (!parent) return;

	//	renderer = parent->GetComponent<MeshRenderer>();
	//	if (!renderer) return;

	//	int index = -1;

	//	for (int i = 0; i < renderer->materials.size(); i++) 
	//		if (renderer->materials[i]->name == material->name) 
	//			index = i;

	//	if (index == -1) {
	//		renderer->materials.push_back(material);
	//		index = renderer->materials.size() - 1;
	//		//parent->AddComponent(material);
	//	}

	//	SetMaterialIndex(index);
	//	materialPath = p.string();
	//};

	//AssetSelector::AssetAction onDeselectMat = [this](fs::path p) {
	//	// remove the material from the renderer's list and decrement material indices
	//	/*std::shared_ptr<MeshRenderer> renderer = nullptr;
	//	std::shared_ptr<GameObject> parent = gameObject.lock();
	//	if (parent) renderer = parent->GetComponent<MeshRenderer>();
	//	if (renderer) {
	//		int index = GetMaterialIndex();
	//		if (index >= 0 && index < renderer->materials.size())
	//			renderer->materials.erase(renderer->materials.begin() + index);
	//		for (auto& mesh : renderer->meshes) {
	//			int index = mesh->GetMaterialIndex();
	//			if (index != -1) mesh->SetMaterialIndex(index-1);
	//		}
	//	}*/
	//	SetMaterialIndex(-1);
	//	materialPath = "";
	//};

	AssetSelector::Show("Material", { ".material" }, onSelectMat, onDeselectMat, fs::path(materialPath), false);
}

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<uint32_t> indices, int materialIndex, int numberOfFaces, std::string name, std::vector<Vector3> bbox, VertexLayoutType type)
{
	this->vertices		= std::move(vertices);
	this->indices		= std::move(indices);
	this->materialIndex = materialIndex;
	this->numberOfFaces = numberOfFaces;
	this->meshName		= name;
	this->bbox			= bbox;
	m_vertexLayout		= Vertex::MakeLayout(type);
}

Mesh::~Mesh() 
{
	if (VAO) glDeleteVertexArrays(1, &VAO);
	if (VBO) glDeleteBuffers(1, &VBO);
	if (EBO) glDeleteBuffers(1, &EBO);
}

void Mesh::Draw() const
{
	if (VAO == 0) return;

	glBindVertexArray(VAO);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
}

void Mesh::DrawColor() const
{
	if (VAOc == 0) return;

	glBindVertexArray(VAOc);

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
}

void Mesh::DrawNormals() const {

	glBindVertexArray(VAO);

	glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
}

void Mesh::DrawWireframe() const
{
	if (VAO == 0) return;
	glBindVertexArray(VAO);

	glLineWidth(1);

	//glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
	//glStencilMask(0x00);

	glEnable(GL_POLYGON_OFFSET_LINE);
	glPolygonOffset(0,-1000);

	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);

	glDisable(GL_POLYGON_OFFSET_LINE);
	glBindVertexArray(0);
}


void Mesh::DrawBoundingBox() const
{
	if (VAOb == 0) return;
	glBindVertexArray(VAOb);

	glLineWidth(4);

	//glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
	//glStencilMask(0x00);

	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glDrawElements(GL_TRIANGLES, bboxIndexCount, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
}


bool Mesh::Init() { Upload(); return true; }

void Mesh::Upload()
{
	indexCount = static_cast<int>(indices.size());

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	// Bind VAO and VBO
	glBindVertexArray(VAO);

	// Link GL_ARRAY_BUFFER to vertices data
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * vertices.size(), vertices.data(), GL_STATIC_DRAW);

	// Link GL_ELEMENT_ARRAY_BUFFER to indices data
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * indices.size(), indices.data(), GL_STATIC_DRAW);

	for (const auto& attibute : m_vertexLayout.attributes)
	{
		glEnableVertexAttribArray(attibute.index);
		glVertexAttribPointer(attibute.index, attibute.numComponents, GL_FLOAT, GL_FALSE, m_vertexLayout.stride, (void*)attibute.offset);
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);


	bboxIndicesList =
	{
		// Top face
		2, 3, 6,
		7, 6, 3,
		// Bottom face
		0, 1, 5,
		5, 4, 0,
		// Left face
		0, 4, 7,
		7, 3, 0,
		// Right face
		5, 1, 6,
		2, 6, 1,
		// Back face
		1, 0, 2,
		3, 2, 0,
		// Front face
		4, 5, 6,
		6, 7, 4,
	};
	bboxIndexCount = bboxIndicesList.size();

	glGenVertexArrays(1, &VAOb);
	glGenBuffers(1, &VBOb);
	glGenBuffers(1, &EBOb);

	// Bind VAO and VBO
	glBindVertexArray(VAOb);

	// Link GL_ARRAY_BUFFER to vertices data
	glBindBuffer(GL_ARRAY_BUFFER, VBOb);
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * bbox.size(), bbox.data(), GL_STATIC_DRAW);

	// Link GL_ELEMENT_ARRAY_BUFFER to indices data
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOb);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * bboxIndicesList.size(), bboxIndicesList.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vector3), (void*)0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);





	//uint64_t id = GetGameObject()->GetId();			//color buffer for mouse picking
	//int r = (id & 0x000000FF) >> 0;
	//int g = (id & 0x0000FF00) >> 8;
	//int b = (id & 0x00FF0000) >> 16;
	//pickingColor = Vector3(r / 255.f, g / 255.f, b / 255.f);


	//glGenVertexArrays(1, &VAOc);
	//glGenBuffers(1, &VBOc);
	//glGenBuffers(1, &EBOc);

	//// Bind VAO and VBO
	//glBindVertexArray(VAOc);

	//// Link GL_ARRAY_BUFFER to vertices data
	//glBindBuffer(GL_ARRAY_BUFFER, VBOc);
	//glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex) * vertices.size(), vertices.data(), GL_STATIC_DRAW);

	//// Link GL_ELEMENT_ARRAY_BUFFER to indices data
	//glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOc);
	//glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * indices.size(), indices.data(), GL_STATIC_DRAW);

	//glEnableVertexAttribArray(0);
	//glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));


	//glBindBuffer(GL_ARRAY_BUFFER, 0);
	//glBindVertexArray(0);
	//glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}
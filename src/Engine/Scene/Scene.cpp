#include "Scene.h"

#include "Utility/ID.h"
#include "Utility/SelectionManager.h"
#include <Components/Mesh.h>
#include <PrintLog/Log.h>
#include <Utility/MainThread.h>
#include "Components/MeshRenderer.h"
#include "Camera/Frustum.h"
#include <Utility/Gizmos.h>

// Constructor
Scene::Scene() : id(ID::GetID()), name("New Scene") {}
Scene::Scene(std::string name, int id) : name(std::move(name)) 
{
	this->id = id == -1 ? ID::GetID() : id;
}

Scene::~Scene() {  }

// Identity
uint64_t Scene::GetId() const			 { return id; }
std::string Scene::GetName() const		 { return name; }
void Scene::SetName(std::string newName) { if (!newName.empty()) name = std::move(newName); }

// Game loop
bool Scene::Init()
{
	if (!scenePath) scenePath = "Assets/SceneFile.scene";

	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Init();
	gameObjectsToInitialize.clear();
	return true;
}

void Scene::Start()
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Start();
	gameObjectsToInitialize.clear();
	CreateSceneAABB();
	CreateSceneOctree();
}

void Scene::PreUpdate(float dt)
{
	MainThread::Process();
	if (!gameObjectsToInitialize.empty())
	{
		for (auto& o : gameObjectsToInitialize) if (o->IsActive()) o->Init();
		gameObjectsToInitialize.clear();
	}
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->PreUpdate(dt);
}

void Scene::Update(float dt)
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->Update(dt);
}

void Scene::PostUpdate(float dt)
{
	for (auto& o : gameObjects) if (o.second->IsActive()) o.second->PostUpdate(dt);
	DestroyQueue();
}

void Scene::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum)
{
	if (frustum) octree.UpdateObjectsVisibility(frustum);
	for (auto& o : gameObjects)
	{
		if (o.second->IsActive() && o.second->GetVisible())  //outline when picking stops working properly when checking "GetVisible()", not sure why
		{		
			switch (drawMode)
			{
			case CHECKERS:
			case TEXTURED:
			default:
				o.second->Render(view, projection, frustum);
				break;
			case TEXTURED_WIREFRAME:
			case WIREFRAME:
				o.second->Render(view, projection, frustum);
				if (o.second->GetComponent<MeshRenderer>() != NULL)	o.second->GetComponent<MeshRenderer>()->RenderWireframe(view, projection);
				break;
			}
			if (o.second->GetSelected() && o.second->GetComponent<MeshRenderer>() != NULL)
			{
				glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
				glStencilMask(0x00);
				glDisable(GL_DEPTH_TEST);
				o.second->GetComponent<MeshRenderer>()->RenderOutline(view, projection);
				glEnable(GL_DEPTH_TEST);			
				glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
				glStencilFunc(GL_ALWAYS, 1, 0xFF);
				glStencilMask(0xFF);
			}	
			glClear(GL_STENCIL_BUFFER_BIT);
			o.second->SetVisible(false); //should reset to false only after camera moves, so this is temporary
		}
	}
	//const auto& selection = SelectionManager::Get().GetSelection();
	//for (const auto& o : selection)
	//{
	//	if (o->IsActive() && o->GetComponent<MeshRenderer>() != nullptr)o->GetComponent<MeshRenderer>()->RenderOutline(view, projection);
	//}
	octree.DebugDraw(glm::vec3(0.5f, 1.0f, 0.2f));
}

void Scene::Enable()
{
	for (auto& o : gameObjects) o.second->Enable();
}

void Scene::Disable()
{
	for (auto& o : gameObjects) o.second->Disable();
}

void Scene::Destroy()
{
	for (auto& o : gameObjects)
	{
		SelectionManager::Get().DeleteGameObject(o.second->GetId());
		o.second->Destroy();
	}
	gameObjects.clear();
	destroyQueue.clear();
}

void Scene::DrawGizmos()
{
	Gizmos::active = true;
	const auto& selection = SelectionManager::Get().GetSelection();

	std::function<void(const std::shared_ptr<GameObject>&)> draw =
		[&](const std::shared_ptr<GameObject>& go)
		{
			if (!go->active) return;
			const bool selected = std::find(selection.begin(), selection.end(), go) != selection.end();

			for (auto& [id, component] : go->GetComponents())
			{
				Gizmos::color = Color::white;
				Gizmos::matrix = Matrix4x4::identity;
				component->OnDrawGizmos();
				if (selected)
				{
					Gizmos::color = Color::white;
					Gizmos::matrix = Matrix4x4::identity;
					component->OnDrawGizmosSelected();
				}
			}
			for (const auto& child : go->GetChildren()) draw(child.second);
		};

	for (auto& go : gameObjects) draw(go.second);
	Gizmos::active = false;
}

// GameObjects management
void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (!gameObject || gameObjects.find(gameObject->GetId()) != gameObjects.end()) return;
	gameObjects.emplace(gameObject->GetId(), gameObject);
	gameObjectsToInitialize.push_back(gameObject);

	SelectionManager::Get().parentObjects.push_back(std::make_pair(gameObject->GetId(), gameObject));
}

void Scene::DeleteGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (!gameObject) return;
	SelectionManager::Get().DeleteGameObject(gameObject->GetId());
	DeleteGameObject(gameObject->GetId());
}

void Scene::DeleteGameObject(uint64_t id)
{
	auto it = gameObjects.find(id);
	if (it == gameObjects.end()) return;

	auto gameObject = it->second;	// Copy the shared_ptr to keep it alive until Destroy() is called
	gameObjects.erase(it);
	gameObject->Destroy();
	GameObject::Delete(gameObject);
}

void Scene::QueueDestroy(std::shared_ptr<GameObject> gameObject)
{
	if (gameObject) destroyQueue.push_back(std::move(gameObject));
}

void Scene::DestroyQueue()
{
	if (destroyQueue.empty()) return;

	auto pending = std::move(destroyQueue);
	destroyQueue.clear();

	for (auto& go : pending)
	{
		if (go->IsDestroyed()) continue;

		if (auto parent = go->GetParent()) parent->DeleteChild(go->GetId());
		DeleteGameObject(go->GetId());
	}
}

// Search
std::shared_ptr<GameObject> Scene::FindGameObjectById(uint64_t id) const
{
	auto it = gameObjects.find(id);
	if (it != gameObjects.end()) return it->second;

	for (const auto& o : gameObjects)
		if (auto found = o.second->FindChildById(id)) return found;
	return nullptr;
}

std::shared_ptr<GameObject> Scene::Find(const std::string& name) const
{
	for (const auto& o : gameObjects)
	{
		if (o.second->GetName() == name) return o.second;
		if (auto found = o.second->FindChildByName(name)) return found;
	}
	return nullptr;
}

const std::unordered_map<uint64_t, std::shared_ptr<GameObject>>& Scene::GetGameObjects() const
{
	return gameObjects;
}

void Scene::DeleteSelectedObject(uint64_t id) const
{
	auto& gameObject = FindGameObjectById(id);
	if (!gameObject || gameObject->IsPendingDestroy() || gameObject->IsDestroyed()) return;

	SelectionManager::Get().DeleteGameObject(gameObject->GetId());
}

void Scene::SetDrawMode(DrawMode drawMode)
{
	bool wasWireframe = this->drawMode == DrawMode::WIREFRAME;
	bool wasCheckers = this->drawMode == DrawMode::CHECKERS;
	bool isWireframe = this->drawMode == DrawMode::WIREFRAME;
	bool isCheckers = this->drawMode == DrawMode::CHECKERS;
	this->drawMode = drawMode;

	if (wasCheckers || isCheckers) {
		for (auto& o : gameObjects) {
			if (o.second->TryGetComponent<MeshRenderer>() != nullptr) {
				auto& materials = o.second->TryGetComponent<MeshRenderer>()->materials;
				for (auto& material : materials) 
					if (material) material->ToggleCheckersTexture(isCheckers);
			}
		}
	}
	if (!isCheckers && (wasWireframe || isWireframe)) {
		for (auto& o : gameObjects) {
			if (o.second->TryGetComponent<MeshRenderer>() != nullptr) {
				auto& materials = o.second->TryGetComponent<MeshRenderer>()->materials;
				for (auto& material : materials) 
					if (material) material->ToggleTransparentTexture(isWireframe);
			}
		}
	}
}

void Scene::RefreshOctreeAABB() {
	CreateSceneAABB();
	CreateSceneOctree();
}

void Scene::ClearSelected() {
	for (const auto& o : gameObjects)
	{
		o.second->SetSelected(false);
	}
}

void Scene::CreateSceneAABB() {
	Vector3 v;

	float bbMinX = 0, bbMinY = 0, bbMinZ = 0, bbMaxX = 0, bbMaxY = 0, bbMaxZ = 0; //asumes the scene overlaps with point 0,0,0 at some point (could be changed)
	for (const auto& o : gameObjects)
	{
		if (o.second->GetBodyType() == BodyType::STATIC) {
			std::vector<Vector3> AABBsMinMaxVec;
			if (o.second->GetComponent<MeshRenderer>() != NULL) AABBsMinMaxVec = o.second->GetComponent<MeshRenderer>()->GetAABBsMinMax();
			else continue;
			for (auto& minMax : AABBsMinMaxVec) {
				for (int i = 0; i < 3; ++i) {
					if (minMax.x < bbMinX) bbMinX = minMax.x;
					if (minMax.x > bbMaxX) bbMaxX = minMax.x;

					if (minMax.y < bbMinY) bbMinY = minMax.y;
					if (minMax.y > bbMaxY) bbMaxY = minMax.y;

					if (minMax.z < bbMinZ) bbMinZ = minMax.z;
					if (minMax.z > bbMaxZ) bbMaxZ = minMax.z;
				}
			}
		}
	}
	std::vector<Vector3> bVertices(8);

	bVertices[0] = Vector3(bbMinX, bbMinY, bbMinZ);
	bVertices[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
	bVertices[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
	bVertices[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
	bVertices[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
	bVertices[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
	bVertices[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
	bVertices[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);

	aabb.SetVertices(bVertices);
}

void Scene::CreateSceneOctree() {
	octree = Octree(aabb);
	for (auto& o : gameObjects)
	{
		if (o.second->GetBodyType() == BodyType::STATIC) {
			octree.Insert(o.second);
		}
	}
}
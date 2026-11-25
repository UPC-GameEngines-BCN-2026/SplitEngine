#include "Scene.h"

#include <algorithm>
#include <functional>

#include "Utility/ID.h"
#include "Utility/SelectionManager.h"
#include <Components/Mesh.h>
#include <PrintLog/Log.h>
#include <Utility/MainThread.h>
#include "Components/MeshRenderer.h"
#include "Camera/Frustum.h"
#include <Utility/Gizmos.h>
#include "SceneManager.h"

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
	if (scenePath.empty()) scenePath = "Assets/SceneFile.scene";

	ForEachRoot([&](auto& go) { if (go->IsActive()) go->Init(); });
	gameObjectsToInitialize.clear();
	return true;
}

void Scene::Start()
{
	ForEachRoot([&](auto& go) { if (go->IsActive()) go->Start(); });
	gameObjectsToInitialize.clear();
	CreateSceneAABB();
	CreateSceneOctree();
}

void Scene::PreUpdate(float dt)
{
	MainThread::Process();
	InitializePending();

	if (SceneManager::GetState() == GameState::Play)
		ForEachRoot([&](auto& go) { if (go->IsActive()) go->PreUpdate(dt); });
}

void Scene::Update(float dt)
{
	if (SceneManager::GetState() == GameState::Play)
		ForEachRoot([&](auto& go) { if (go->IsActive()) go->Update(dt); });
}

void Scene::PostUpdate(float dt)
{
	if (SceneManager::GetState() == GameState::Play)
		ForEachRoot([&](auto& go) { if (go->IsActive()) go->PostUpdate(dt); });

	ForEachRoot([](auto& go) { go->ApplyPending(); });
	ProcessDestroyQueue();
}

//void Scene::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum)
//{
//	const bool wireframe = drawMode == WIREFRAME || drawMode == TEXTURED_WIREFRAME;
//	const auto& selection = SelectionManager::Get().GetSelection();
//
//	if (frustum) octree.UpdateObjectsVisibility(frustum);
//	std::function<void(const std::shared_ptr<GameObject>&)> render = [&](const std::shared_ptr<GameObject>& go)
//		{
//			if (go->IsActive())  //outline when picking stops working properly when checking "GetVisible()", not sure why
//			{
//				if (go->GetVisible())
//				{
//					if (auto* mr = go->TryGetComponent<MeshRenderer>())
//					{
//						if (wireframe) mr->RenderWireframe(view, projection);
//
//						if (std::find(selection.begin(), selection.end(), go) != selection.end() || go->GetSelected())
//						{
//							glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
//							glStencilMask(0x00);
//							glDisable(GL_DEPTH_TEST);
//							mr->RenderOutline(view, projection);
//							glEnable(GL_DEPTH_TEST);
//							glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
//							glStencilFunc(GL_ALWAYS, 1, 0xFF);
//							glStencilMask(0xFF);
//						}
//					}
//
//					glClear(GL_STENCIL_BUFFER_BIT);
//				}
//
//				for (const auto& child : go->GetChildren())
//					if (child.second->IsActive()) render(child.second);
//			};
//		};
//
//	ForEachRoot([&](auto& go) {
//			if (go->IsActive()) render(go);
//			go->SetVisible(false); //should reset to false only after camera moves, so this is temporary
//		});
//
//	//octree.DebugDraw(glm::vec3(0.5f, 1.0f, 0.2f));
//}
//
//void Scene::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum)
//{
//	const bool wireframe = drawMode == WIREFRAME || drawMode == TEXTURED_WIREFRAME;
//	const auto& selection = SelectionManager::Get().GetSelection();
//
//	if (frustum) octree.UpdateObjectsVisibility(frustum);
//	std::function<void(const std::shared_ptr<GameObject>&)> render = [&](const std::shared_ptr<GameObject>& go)
//		{
//			go->RenderComponents(view, projection, frustum);
//
//			if (auto* mr = go->TryGetComponent<MeshRenderer>())
//			{
//				if (wireframe) mr->RenderWireframe(view, projection);
//
//				if (std::find(selection.begin(), selection.end(), go) != selection.end() || go->GetSelected())
//				{
//					glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
//					glStencilMask(0x00);
//					glDisable(GL_DEPTH_TEST);
//					mr->RenderOutline(view, projection);
//					glEnable(GL_DEPTH_TEST);
//					glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
//					glStencilFunc(GL_ALWAYS, 1, 0xFF);
//					glStencilMask(0xFF);
//				}
//			}
//
//			glClear(GL_STENCIL_BUFFER_BIT);
//
//			for (const auto& child : go->GetChildren())
//				if (child.second->IsActive()) render(child.second);
//		};
//
//	ForEachRoot([&](auto& go) { if (go->IsActive()) render(go); });
//}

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
}

void Scene::Enable()
{
	ForEachRoot([&](auto& go) { go->Enable(); });
}

void Scene::Disable()
{
	ForEachRoot([&](auto& go) { go->Disable(); });
}

void Scene::Destroy()
{
	for (auto& o : gameObjects)
	{
		SelectionManager::Get().RemoveGameObject(o.second->GetId());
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

	ForEachRoot([&](auto& go) { draw(go); });
	Gizmos::active = false;
}

// GameObjects management
void Scene::AddGameObject(std::shared_ptr<GameObject> gameObject)
{
	if (!gameObject || gameObjects.find(gameObject->GetId()) != gameObjects.end()) return;
	gameObject->scene = this;
	gameObjects.emplace(gameObject->GetId(), gameObject);
	gameObjectsToInitialize.push_back(gameObject);

	SelectionManager::Get().parentObjects.push_back(std::make_pair(gameObject->GetId(), gameObject));
}

void Scene::DestroyById(uint64_t id) const
{
	GameObject::Delete(FindGameObjectById(id));
}

void Scene::InitializePending()
{
	while (!gameObjectsToInitialize.empty())
	{
		auto pending = std::move(gameObjectsToInitialize);
		gameObjectsToInitialize.clear();

		for (auto& o : pending)
		{
			if (!o->IsActive() || o->IsPendingDestroy()) continue;
			o->Init();
			if (SceneManager::GetState() != GameState::Edit) o->Start();
		}
	}
}

void Scene::QueueDestroy(std::shared_ptr<GameObject> gameObject)
{
	if (gameObject) destroyQueue.push_back(std::move(gameObject));
}

void Scene::ProcessDestroyQueue()
{
	while (!destroyQueue.empty())
	{
		auto pending = std::move(destroyQueue);
		destroyQueue.clear();

		for (auto& go : pending)
		{
			if (!go || go->IsDestroyed()) continue;

			go->RemoveFromParent();
			Unregister(go);
			go->Destroy();
		}
	}
}

void Scene::Unregister(const std::shared_ptr<GameObject>& go)
{
	for (auto& [id, child] : go->GetChildren()) Unregister(child);
	SelectionManager::Get().RemoveGameObject(go->GetId());
	gameObjects.erase(go->GetId());
}

void Scene::ClearSelected() 
{
	for (const auto& o : gameObjects)
		o.second->SetSelected(false);
}

// Search
std::shared_ptr<GameObject> Scene::FindGameObjectById(uint64_t id) const
{
	auto it = gameObjects.find(id);
	return it != gameObjects.end() ? it->second : nullptr;
}

std::shared_ptr<GameObject> Scene::Find(const std::string& name) const
{
	for (const auto& o : gameObjects)
		if (o.second->GetName() == name) return o.second;
	return nullptr;
}

const std::unordered_map<uint64_t, std::shared_ptr<GameObject>>& Scene::GetGameObjects() const
{
	return gameObjects;
}

const std::unordered_map<uint64_t, std::shared_ptr<GameObject>> Scene::GetAllGameObjects(std::unordered_map<uint64_t, std::shared_ptr<GameObject>> objects) const
{
	std::unordered_map<uint64_t, std::shared_ptr<GameObject>> allGameObjects;
	if (objects.empty()) objects = gameObjects;
	for (auto& [id, go] : objects) {
		auto& children = go->GetChildrenMap();
		if (!children.empty()) 
			for (auto& [idChild, child] : GetAllGameObjects(children)) 
				allGameObjects.emplace(idChild, child);
		allGameObjects.emplace(id, go);
	}
	return allGameObjects;
}

void Scene::DeleteSelectedObject(uint64_t id) const
{
	auto& gameObject = FindGameObjectById(id);
	if (!gameObject || gameObject->IsPendingDestroy() || gameObject->IsDestroyed()) return;

	SelectionManager::Get().DeleteGameObject(gameObject->GetId());
}

void Scene::SetDrawMode(DrawMode drawMode)
{
	bool wasWireframe	= this->drawMode == DrawMode::WIREFRAME;
	bool wasCheckers	= this->drawMode == DrawMode::CHECKERS;
	bool isWireframe	= drawMode == DrawMode::WIREFRAME;
	bool isCheckers		= drawMode == DrawMode::CHECKERS;
	this->drawMode		= drawMode;

	if (wasCheckers || isCheckers)
		for (auto& o : gameObjects)
			if (auto* renderer = o.second->TryGetComponent<MeshRenderer>())
				for (auto& material : renderer->materials)
					if (material) material->ToggleCheckersTexture(isCheckers);

	if (!isCheckers && (wasWireframe || isWireframe))
		for (auto& o : gameObjects)
			if (auto* renderer = o.second->TryGetComponent<MeshRenderer>())
				for (auto& material : renderer->materials)
					if (material) material->ToggleTransparentTexture(isWireframe);
}

void Scene::RefreshOctreeAABB() {
	CreateSceneAABB();
	CreateSceneOctree();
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
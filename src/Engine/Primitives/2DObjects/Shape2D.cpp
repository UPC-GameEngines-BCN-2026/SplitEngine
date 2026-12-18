#include "Shape2D.h"
#include "GameObject/GameObject.h"
#include <Components/SpriteRenderer.h>
#include <Utility/SelectionManager.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/Config.h>

namespace Engine
{
	std::shared_ptr<GameObject> Shape2D::Create(const std::string& fileName, std::shared_ptr<GameObject> parent)
	{
		auto go = GameObject::Initialize(fileName, parent);

		auto renderer = go->AddComponent<SpriteRenderer>();
		renderer->sprite.Load("Assets/Primitives/2D/" + fileName + ".png");

		SelectionManager::Get().ClearSelection();
		SelectionManager::Get().Select(go);
		return go;
	}
}
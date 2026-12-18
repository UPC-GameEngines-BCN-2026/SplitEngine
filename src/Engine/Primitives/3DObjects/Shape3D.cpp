#include "Shape3D.h"

#include <cmath>
#include <string>
#include <utility>

#include "GameObject/GameObject.h"
#include <Components/SpriteRenderer.h>
#include <Utility/SelectionManager.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/Config.h>

namespace Engine
{
    std::shared_ptr<GameObject> Shape3D::Create(ShapeType type, std::shared_ptr<GameObject> parent)
    {
        std::string name;

        switch (type)
        {
        case ShapeType::Cube:     name = "Cube";     break;
        case ShapeType::Sphere:   name = "Sphere";   break;
        case ShapeType::Capsule:  name = "Capsule";  break;
        case ShapeType::Cilynder: name = "Cilynder"; break;
        case ShapeType::Cone:     name = "Cone";     break;
        default: return nullptr;
        }

        auto go = GameObject::Initialize(name, parent);

        auto renderer = go->AddComponent<MeshRenderer>();
        renderer->AddModel("Assets/Primitives/3D/" + name + ".fbx");

        SelectionManager::Get().ClearSelection();
        SelectionManager::Get().Select(go);

        return go;
    }
}
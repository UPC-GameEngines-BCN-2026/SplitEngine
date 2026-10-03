#pragma once
#include "WindowsManager.h"

#include "GameObject/GameObject.h"

class Inspector : public WindowsManager
{
public:
    Inspector();

    void DrawWindow() override;

    void DrawGameObject(std::shared_ptr<GameObject> object);
    void DrawComponent(Component* component, bool canBeDisabled = true);

};

#pragma once
#include "WindowsManager.h"

#include "GameObject/GameObject.h"

class Inspector : public WindowsManager
{
public:
    Inspector();

    void SetObject(std::shared_ptr<GameObject> object);

    void DrawWindow() override;

    void DrawComponent(Component* component, bool canBeDisabled = true);

private:
    std::shared_ptr<GameObject> object = nullptr;
};

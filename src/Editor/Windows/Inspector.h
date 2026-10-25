#pragma once
#include "WindowsManager.h"

#include "Engine/GameObject/GameObject.h"
#include <Editor/Font/IconsFontAwesome6.h>

class Inspector : public WindowsManager
{
public:
    Inspector();

    void DrawWindow() override;

    void DrawGameObject(std::shared_ptr<GameObject> object);
    void DrawComponent(Component* component, bool canBeDisabled = true);

private:
    const char* lockLabel = ICON_FA_UNLOCK;
};

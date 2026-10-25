#pragma once
#include "WindowsManager.h"

#include "Engine/GameObject/GameObject.h"
#include <Editor/Font/IconsFontAwesome6.h>
#include <Engine/Utility/IAsset.h>

class Inspector : public WindowsManager
{
public:
    Inspector();

    void DrawWindow() override;

    void DrawAsset(std::shared_ptr<IAsset> asset);
    void DrawGameObject(std::shared_ptr<GameObject> object);
    void DrawComponent(Component* component, bool canBeDisabled = true);

private:
    const char* lockLabel = ICON_FA_UNLOCK;
};

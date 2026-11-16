#pragma once
#include "WindowsManager.h"

#include "GameObject/GameObject.h"
#include <Font/IconsFontAwesome6.h>
#include <Utility/IAsset.h>

class Inspector : public WindowsManager
{
public:
    Inspector();

    void DrawWindow() override;

    void DrawAsset(std::shared_ptr<IAsset> asset);
    void DrawGameObject(std::shared_ptr<GameObject> object);
    void DrawComponent(std::shared_ptr<Component> component, bool canBeDisabled = true);
    void SetAssetDropTarget(std::shared_ptr<GameObject> object);

private:
    const char* lockLabel = ICON_FA_UNLOCK;
};

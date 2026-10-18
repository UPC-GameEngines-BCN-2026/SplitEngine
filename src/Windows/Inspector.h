#pragma once
#include "WindowsManager.h"

#include "GameObject/GameObject.h"
#include <Font/IconsFontAwesome6.h>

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

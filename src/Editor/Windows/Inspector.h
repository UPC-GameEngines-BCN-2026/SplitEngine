#pragma once
#include "WindowsManager.h"

#include "GameObject/GameObject.h"
#include <Font/IconsFontAwesome6.h>
#include <Utility/IAsset.h>

namespace Editor
{
    using namespace Engine;

    class Inspector : public WindowsManager
    {
    public:
        Inspector();

        void DrawWindow() override;

        void DrawAsset(std::shared_ptr<IAsset> asset);
        void DrawResource(Meta* resource);
        void DrawGameObject(std::shared_ptr<GameObject> object);
        void DrawComponent(std::shared_ptr<Component> component, bool canBeDisabled = true);
        void SetAssetDropTarget(std::shared_ptr<GameObject> object);

    private:
        void DrawActiveAndName(const std::shared_ptr<GameObject>& object);
        void CommitObjectEdit(const std::shared_ptr<GameObject>& object, json before);
        void TrackComponentEdit(std::shared_ptr<Component> component);
        void PushComponentActiveEdit(std::shared_ptr<Component> component);

    private:
        const char* lockLabel = ICON_FA_UNLOCK;
        json objectEditStart;
        uint64_t objectEditId = 0;
        std::unordered_map<uint64_t, json> componentEditStart;
        std::shared_ptr<GameObject> objectSelected = nullptr;
    };
}
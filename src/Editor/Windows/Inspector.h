#pragma once
#include "WindowsManager.h"

#include "GameObject/GameObject.h"
#include <Font/IconsFontAwesome6.h>
#include <Utility/IAsset.h>

namespace Editor
{
    class Inspector : public WindowsManager
    {
    public:
        Inspector();

        void DrawWindow() override;

        void DrawAsset(std::shared_ptr<Engine::IAsset> asset);
        void DrawResource(Engine::Meta* resource);
        void DrawGameObject(std::shared_ptr<Engine::GameObject> object);
        void DrawComponent(std::shared_ptr<Engine::Component> component, bool canBeDisabled = true);
        void SetAssetDropTarget(std::shared_ptr<Engine::GameObject> object);

    private:
        void DrawActiveAndName(const std::shared_ptr<Engine::GameObject>& object);
        void CommitObjectEdit(const std::shared_ptr<Engine::GameObject>& object, json before);
        void TrackComponentEdit(std::shared_ptr<Engine::Component> component);
        void PushComponentActiveEdit(std::shared_ptr<Engine::Component> component);

    private:
        const char* lockLabel = ICON_FA_UNLOCK;
        json objectEditStart;
        uint64_t objectEditId = 0;
        std::unordered_map<uint64_t, json> componentEditStart;
        std::shared_ptr<Engine::GameObject> objectSelected = nullptr;
    };
}
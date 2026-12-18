#include "LayersWindow.h"
#include <imgui.h>
#include <imgui_stdlib.h>
#include <algorithm>
#include <string>
#include "WindowRegistry.h"
#include "Utility/LayerManager.h"
/*Engine should not include Editor classes*/ #include "Font/IconsFontAwesome6.h"

namespace Editor
{
    LayersWindow::LayersWindow()
    {
        this->name = "Layers";
        this->showWindow = false;
    }

    void LayersWindow::DrawWindow()
    {
        if (!showWindow) return;

        auto& layerManager = Engine::LayerManager::Get();

        static std::string newLayerName;
        static int nextLayerId = 0;

        ImGui::SetNextWindowSize(ImVec2(500, 300), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("Layer Manager", &showWindow))
        {
            ImGui::SeparatorText("Add Layer");

            //ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputText("##NewLayerName", &newLayerName);

            ImGui::SameLine();

            if (ImGui::Button(ICON_FA_SQUARE_PLUS) && !newLayerName.empty())
            {
                layerManager.AddLayer(newLayerName);
                newLayerName.clear();
            }

            ImGui::Spacing();

            ImGui::SeparatorText("Layers");

            if (ImGui::BeginTable("LayerTable", 3,
                ImGuiTableFlags_Borders |
                ImGuiTableFlags_RowBg |
                ImGuiTableFlags_Resizable |
                ImGuiTableFlags_SizingStretchProp))
            {
                ImGui::TableSetupColumn("Order", ImGuiTableColumnFlags_WidthFixed, 60.0f);
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 200.f);
                ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                ImGui::TableHeadersRow();

                int removeId = -1;

                auto& order = layerManager.GetOrder();

                for (int i = 0; i < order.size(); ++i)
                {
                    uint64_t id = order[i];
                    auto* layer = layerManager.GetLayer(id);
                    if (!layer) continue;

                    ImGui::PushID(id);

                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%d", i);

                    ImGui::TableSetColumnIndex(1);

                    bool disabled = layerManager.IsDefault(id);

                    ImGui::BeginDisabled(disabled);

                    ImGui::SetNextItemWidth(-FLT_MIN);

                    ImGui::InputText("##Name", &*layer);

                    ImGui::EndDisabled();

                    ImGui::TableSetColumnIndex(2);

                    ImGui::BeginDisabled(disabled);
                    if (ImGui::Button(ICON_FA_TRASH))
                        removeId = id;
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    if (ImGui::Button(ICON_FA_ARROW_UP))
                        layerManager.MoveLayerUp(id);
                    ImGui::SameLine();
                    if (ImGui::Button(ICON_FA_ARROW_DOWN))
                        layerManager.MoveLayerDown(id);

                    ImGui::PopID();
                }

                ImGui::EndTable();

                if (removeId != -1)
                    layerManager.RemoveLayer(removeId);
            }
        }

        ImGui::End();
    }

    // Auto-registration of the LayersWindow in the WindowRegistry
    namespace
    {
        bool registered = Editor::WindowRegistry::Register([]() -> std::unique_ptr<Editor::WindowsManager> { return std::make_unique<Editor::LayersWindow>(); });
    }
}
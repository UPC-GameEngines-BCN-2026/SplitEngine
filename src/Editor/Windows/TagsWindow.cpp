#include "TagsWindow.h"
#include <imgui.h>
#include <imgui_stdlib.h>
#include <algorithm>
#include <string>
#include "WindowRegistry.h"
#include "Utility/TagManager.h"
/*Engine should not include Editor classes*/ #include "Font/IconsFontAwesome6.h"

namespace Editor
{
    TagsWindow::TagsWindow()
    {
        this->name = "Tags";
        this->showWindow = false;
    }

    void TagsWindow::DrawWindow()
    {
        if (!showWindow) return;

        auto& tagManager = Engine::TagManager::Get();

        static std::string newTagName;
        static int nextTagId = 0;

        ImGui::SetNextWindowSize(ImVec2(500, 300), ImGuiCond_Appearing);

        if (ImGui::Begin("Tag Manager", &showWindow))
        {
            ImGui::SeparatorText("Add Tag");

            //ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputText("##NewTagName", &newTagName);

            ImGui::SameLine();

            if (ImGui::Button(ICON_FA_SQUARE_PLUS) && !newTagName.empty())
            {
                tagManager.AddTag(newTagName);
                newTagName.clear();
            }

            ImGui::Spacing();

            ImGui::SeparatorText("Tags");

            if (ImGui::BeginTable("TagTable", 3,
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

                auto& order = tagManager.GetOrder();

                for (int i = 0; i < order.size(); ++i)
                {
                    uint64_t id = order[i];
                    auto* tag = tagManager.GetTag(id);
                    if (!tag) continue;

                    ImGui::PushID(id);

                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%d", i);

                    ImGui::TableSetColumnIndex(1);

                    bool disabled = tagManager.IsDefault(id);

                    ImGui::BeginDisabled(disabled);

                    ImGui::SetNextItemWidth(-FLT_MIN);

                    ImGui::InputText("##Name", &*tag);

                    ImGui::EndDisabled();

                    ImGui::TableSetColumnIndex(2);

                    ImGui::BeginDisabled(disabled);
                    if (ImGui::Button(ICON_FA_TRASH))
                        removeId = id;
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    if (ImGui::Button(ICON_FA_ARROW_UP))
                        tagManager.MoveTagUp(id);
                    ImGui::SameLine();
                    if (ImGui::Button(ICON_FA_ARROW_DOWN))
                        tagManager.MoveTagDown(id);

                    ImGui::PopID();
                }

                ImGui::EndTable();

                if (removeId != -1)
                    tagManager.RemoveTag(removeId);
            }
        }

        ImGui::End();
    }

    // Auto-registration of the TagsWindow in the WindowRegistry
    namespace
    {
        bool registered = Editor::WindowRegistry::Register([]() -> std::unique_ptr<Editor::WindowsManager> { return std::make_unique<Editor::TagsWindow>(); });
    }
}
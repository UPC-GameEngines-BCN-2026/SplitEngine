#pragma once

#include <functional>
#include <imgui.h>

#include "Utility/FileSystem.h"

class UIWidgets {
public:
	template <class T>
	static void AssetsSelector(std::string& ext, std::function<void(fs::path&)> action);
private:
	static bool AssetsSelectorTable(std::vector<Asset> assets);
	static void ApplyFilter(std::vector<Asset> assets);

    static bool showingScene;
    static char filterBuf[128];
    static fs::path selected;
    static std::vector<Asset> assetsFromFiles;
    static std::vector<Asset> assetsFromScene;
    static std::vector<int> visible;
};


// TODO: make the popup appear on the mouse/button position
//       add a close button and close if outsie clicked
//       improve table visually
//       allow multiple extensions
template <class T>
inline void UIWidgets::AssetsSelector(std::string& ext, std::function<void(fs::path&)> action)
{
    bool open = false;

    if (ImGui::Button("Test")) {
        ImGui::OpenPopup("##AssetSelector");

        std::error_code ec;
	    assetsFromFiles = FileSystem::GetAssetsByExtension(ext, ec);
	    assetsFromScene = std::vector<Asset>(); // get assets of type T from scene
        ApplyFilter(showingScene ? assetsFromScene : assetsFromFiles);
    }

	if (ImGui::BeginPopupModal("##AssetSelector", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {

		ImGui::BeginTabBar("##AssetsTabs");
		if (ImGui::BeginTabItem("Assets"))
		{
            open = AssetsSelectorTable(assetsFromFiles);
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Scene"))
		{
			open = AssetsSelectorTable(assetsFromScene);
			ImGui::EndTabItem();
		}

        ImGui::EndTabBar();

		ImGui::EndPopup();
	}

    if (open)
    {
        ImGui::CloseCurrentPopup();
        action(selected);
    }
}

inline bool UIWidgets::AssetsSelectorTable(std::vector<Asset> assets)
{
    bool open = false;

	const ImGuiTableFlags tableFlags =
		ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ContextMenuInBody |
		ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersV | ImGuiTableFlags_SizingStretchProp;

    //ImGui::SetNextItemWidth(220.0f);
    if (ImGui::InputTextWithHint("##filter", "Filter by name...", filterBuf, sizeof(filterBuf))) ApplyFilter(assets);

	if (ImGui::BeginTable("AssetsTable", 2, tableFlags, ImVec2(200.0f, 400.0f))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch, 3.0f);
		ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableHeadersRow();

        ImGuiListClipper clipper;
        clipper.Begin(visible.size());
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                const Asset& a = assets[visible[row]];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();

                ImGui::PushID(row);
                const std::string label = a.name;
                const bool isSelected = (a.path == selected);

                if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
                {
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    {
                        selected = a.path;
                        open = true;
                    }
                    else selected = a.path;
                }
                
                ImGui::PopID();

                ImGui::TableNextColumn();
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.f));
                ImGui::Text(FileSystem::ToUtf8(a.path).c_str());
                ImGui::PopStyleColor();
            }
        }

        ImGui::EndTable();
	}
    return open;
}

inline void UIWidgets::ApplyFilter(std::vector<Asset> assets)
{
    visible.clear();
    for (int i = 0; i < assets.size(); i++) {
        Asset& a = assets[i];
        const std::string lower = FileSystem::ToLower(filterBuf);
        if (!lower.empty() && FileSystem::ToLower(a.name).find(lower) == std::string::npos) continue;
        visible.push_back(i);
    }
}

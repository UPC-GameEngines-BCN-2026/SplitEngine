#pragma once

#include <functional>
#include <imgui.h>

#include "Utility/FileSystem.h"

class UIWidgets {
public:
	template <class T>
	static void AssetsSelector(std::string& ext, std::function<void(fs::path&)> action);
private:
	static void AssetsSelectorTable(std::vector<Asset> assets, std::function<void(fs::path&)> action);

    static char filterBuf[128];
    static std::vector<Asset> assets;
};

template <class T>
void UIWidgets::AssetsSelector(std::string& ext, std::function<void(fs::path&)> action)
{
	std::error_code ec;
	auto& assetsFromFiles = FileSystem::GetAssetsByExtension(ext, ec);
	auto& assetsFromScene = std::vector<Asset>(); // get assets of type T from scene

	if (ImGui::BeginPopupModal("##AssetSelector", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {

		ImGui::BeginTabBar("##AssetsTabs");
		if (ImGui::BeginTabItem("Assets"))
		{
			AssetsSelectorTable(assetsFromFiles, action);
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Scene"))
		{
			AssetsSelectorTable(assetsFromScene, action);
			ImGui::EndTabItem();
		}

		ImGui::EndPopup();
	}

	//show selector
	//if selected -> action(path)
}

void UIWidgets::AssetsSelectorTable(std::vector<Asset> assets, std::function<void(fs::path&)> action)
{
	const ImGuiTableFlags tableFlags =
		ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_ContextMenuInBody |
		ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersV | ImGuiTableFlags_SizingStretchProp;

	if (ImGui::BeginTable("AssetsTable", 2, tableFlags, ImVec2(0.0f, 0.0f))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch, 3.0f);
		ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableHeadersRow();

        //ImGui::SetNextItemWidth(220.0f);
        if (ImGui::InputTextWithHint("##filter", "Filter by name...", filterBuf, sizeof(filterBuf))) visible;

        ImGuiListClipper clipper;
        clipper.Begin(visible.size());
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                const FileEntry& e = visible[row];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();

                ImGui::PushID(row);
                const std::string label = GetFileLabel(e);
                //const std::string label = (e.isDir ? ICON_FA_FOLDER " " : ICON_FA_FILE " ") + e.name;
                const bool isSelected = (e.path == selected);

                if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
                {
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    {
                        if (e.isDir) pendingDir = e.path;
                        else
                        {
                            selected = e.path;
                            open = true;
                        }
                    }
                    else if (!e.isDir) selected = e.path;
                }
                ImGui::OpenPopupOnItemClick("##TableItemPopup", ImGuiPopupFlags_MouseButtonRight);
                auto ctxRes = ShowContextMenu(e.path, e.isDir);
                switch (ctxRes)
                {
                case OPEN:
                    open = true;
                    break;
                case DEL:
                    ImGui::OpenPopup("Confirm delete");
                    break;
                case RENAME:
                    ImGui::OpenPopup("Rename item");
                    break;
                case NONE:
                default:
                    break;
                }

                if (!ShowDeletePopup(e.path)) ShowRenamePopup(e.path);

                ImGui::PopID();

                ImGui::TableNextColumn();
                if (!e.isDir) ImGui::TextUnformatted(FileSystem::FormatSize(e.size).c_str());

                ImGui::TableNextColumn();
                ImGui::TextUnformatted(FileSystem::FormatTime(e.modified).c_str());
            }
        }
	}
}
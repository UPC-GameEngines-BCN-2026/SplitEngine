#pragma once

#include <algorithm>
#include <functional>
#include <system_error>
#include <string>
#include <unordered_set>
#include <vector>

#include <imgui.h>

#include "SelectorAction.h"
#include "Utility/FileSystem.h"
#include "Utility/MetaFiles/Meta.h"

namespace Editor
{
    using namespace Engine;

    class AssetSelector
    {
    public:
        using AssetAction = std::function<void(const fs::path&)>;

        void Show(const char* name, const std::unordered_set<fs::path>& extensions, AssetAction selectAction, AssetAction deselectAction, fs::path currentAsset = "", bool showExtension = true);

    private:
        bool AssetSelectorList(const std::vector<Asset>& assets, const char* filter);

        std::vector<int> GetVisibleAssets(const std::vector<Asset>& assets, const char* filter);

        Asset* FindAsset(const std::vector<Asset>& assets, UID id);
        Asset* FindAsset(const std::vector<Asset>& assets, fs::path& path);

        bool showingScene = false;
        bool popupPositionSet = false;
        char fileFilter[128] = {};
        char sceneFilter[128] = {};
        Asset* selected = nullptr;
        ImVec2 popupPosition = {};
        std::vector<Asset> assetsFromFiles;
        std::vector<Asset> assetsFromScene;
    };


    inline void AssetSelector::Show(const char* name, const std::unordered_set<fs::path>& extensions, AssetAction selectAction, AssetAction deselectAction, fs::path currentAsset, bool showExtension)
    {
        SelectorAction action = NO_ACTION;

        ImGui::PushID(name);

        bool hasCurrentAsset = !currentAsset.empty();

        if (!hasCurrentAsset) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextUnformatted(name);
        if (!hasCurrentAsset) ImGui::PopStyleColor();
        ImGui::SameLine();
        const std::string selectedText = hasCurrentAsset ? (showExtension ? FileSystem::ToUtf8(currentAsset.filename()) : currentAsset.stem().string()) : "Select Asset...";
        if (ImGui::Button(selectedText.c_str()))
        {
            popupPosition = ImGui::GetItemRectMin();
            popupPosition.y = ImGui::GetItemRectMax().y + 4.0f;
            popupPositionSet = true;

            std::error_code ec;
            assetsFromFiles = FileSystem::GetAssetsByExtension(extensions, ec, showExtension);
            assetsFromScene = std::vector<Asset>(); // TODO: get assets of type T from scene

            if (hasCurrentAsset) selected = FindAsset(assetsFromFiles, currentAsset);
            else selected = nullptr;
            fileFilter[0] = '\0';
            sceneFilter[0] = '\0';
            showingScene = false;

            ImGui::OpenPopup("##AssetSelector");
        }

        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
            {
                fs::path path = (char*)payload->Data;
                if (extensions.count(path.extension())) selectAction(path);
                else {
                    std::error_code ec;
                    if (FileSystem::HasValidMetaFile(path, ec)) {
                        fs::path metaPath = FileSystem::GetMetaPath(path, ec);
                        fs::path libPath = Json::Load<Meta>(metaPath.string().c_str()).m_assetPath;
                        if (extensions.count(libPath.extension())) selectAction(libPath);
                    }
                }
            }
            ImGui::EndDragDropTarget();
        }

        if (popupPositionSet)
        {
            ImGui::SetNextWindowPos(popupPosition, ImGuiCond_Appearing);
            popupPositionSet = false;
        }

        if (ImGui::BeginPopup("##AssetSelector", ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Select an asset");
            ImGui::SameLine();

            if (ImGui::BeginTabBar("##AssetsTabs"))
            {
                if (ImGui::BeginTabItem("Assets"))
                {
                    showingScene = false;

                    ImGui::SetNextItemWidth(420.0f);
                    ImGui::InputTextWithHint("##FileFilter", "Search assets...", fileFilter, sizeof(fileFilter));

                    if (AssetSelectorList(assetsFromFiles, fileFilter)) action = ASSET_SELECTED;

                    ImGui::EndTabItem();
                }
                /*
                if (ImGui::BeginTabItem("Scene"))
                {
                    showingScene = true;

                    ImGui::SetNextItemWidth(420.0f);
                    ImGui::InputTextWithHint("##SceneFilter", "Search scene assets...", sceneFilter, sizeof(sceneFilter));

                    if (AssetSelectorList(assetsFromScene, sceneFilter)) action = ASSET_SELECTED;

                    ImGui::EndTabItem();
                }
                */
                ImGui::EndTabBar();
            }

            ImGui::Separator();

            ImGui::Text("Selected: %s", selected ? FileSystem::ToUtf8(selected->relative / selected->name).c_str() : "(none)");

            ImGui::BeginDisabled(!selected);

            if (ImGui::Button("Select"))
            {
                action = ASSET_SELECTED;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();

            ImGui::SameLine();

            ImGui::BeginDisabled(!hasCurrentAsset);

            if (ImGui::Button("Deselect"))
            {
                action = ASSET_DESELECTED;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();

            ImGui::SameLine();

            if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }

        ImGui::PopID();

        switch (action)
        {
        case ASSET_SELECTED:
            if (selected) {
                selectAction(selected->path);
                selected = nullptr;
            }
            break;
        case ASSET_DESELECTED:
            if (hasCurrentAsset) {
                deselectAction(currentAsset);
                selected = nullptr;
            }
            break;
        case NO_ACTION:
        default:
            break;
        }
    }


    inline std::vector<int> AssetSelector::GetVisibleAssets(const std::vector<Asset>& assets, const char* filter)
    {
        std::vector<int> result;
        const std::string query = FileSystem::ToLower(std::string(filter));
        result.reserve(assets.size());

        for (int i = 0; i < static_cast<int>(assets.size()); ++i)
        {
            const Asset& asset = assets[i];
            const std::string name = FileSystem::ToLower(asset.name);
            const std::string path = FileSystem::ToLower(FileSystem::ToUtf8(asset.relative / asset.name));

            if (query.empty() || name.find(query) != std::string::npos || path.find(query) != std::string::npos)
                result.push_back(i);
        }

        return result;
    }

    inline Asset* AssetSelector::FindAsset(const std::vector<Asset>& assets, UID id)
    {
        for (Asset asset : assets)
            if (asset.id == id)
                return new Asset(asset);

        return nullptr;
    }

    inline Asset* AssetSelector::FindAsset(const std::vector<Asset>& assets, fs::path& path)
    {
        for (Asset asset : assets)
            if (asset.path == path)
                return new Asset(asset);

        return nullptr;
    }

    inline bool AssetSelector::AssetSelectorList(const std::vector<Asset>& assets, const char* filter)
    {
        bool confirmed = false;

        const std::vector<int> visible = GetVisibleAssets(assets, filter);

        ImGuiTableFlags flags =
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_SizingStretchProp |
            ImGuiTableFlags_BordersInnerV;

        if (ImGui::BeginTable("##AssetList", 2, flags, ImVec2(520.0f, 320.0f)))
        {
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Relative path", ImGuiTableColumnFlags_WidthStretch, 1.5f);

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(visible.size()));

            while (clipper.Step())
            {
                for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
                {
                    const Asset& asset = assets[visible[row]];

                    ImGui::PushID(visible[row]);

                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();

                    const bool isSelected = selected && asset.path == selected->path;
                    const bool clicked = ImGui::Selectable(asset.name.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick);

                    if (clicked)
                    {
                        selected = new Asset(asset);
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                        {
                            confirmed = true;
                            ImGui::CloseCurrentPopup();
                        }
                    }

                    ImGui::TableNextColumn();

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

                    ImGui::TextUnformatted(asset.relative.string().c_str());

                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }

        return confirmed;
    }
}
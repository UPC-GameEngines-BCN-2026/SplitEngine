#include "FileManagerWindow.h"
#include <imgui.h>
#include <glad/glad.h>
#include <SDL3/SDL_version.h>
#include <glm/glm.hpp>
#include "WindowRegistry.h"
#include "Input/DropHandler.h"
#include <Font/IconsFontAwesome6.h>

FileManagerWindow::FileManagerWindow()
{
    this->name = "FileManager";
    DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) { /* load ctx.path and add game object */ });
    DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
    if (!Navigate(fs::current_path().append(startDir))) Navigate(fs::current_path());
}

void FileManagerWindow::DrawWindow()
{
    if (!showWindow) return;

    bool chosen = false;

    ImGui::SetNextWindowSize(ImVec2(760, 500), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Assets manager", &showWindow))
    {
        ImGui::End();
        return;
    }

    if (hovered) {
        ImGui::SetWindowFocus();
        hovered = false;
    }
    position = ImGui::GetWindowPos();
    size = ImGui::GetWindowSize();

    fs::path pendingDir;

    if (ImGui::Button(ICON_FA_ARROW_UP)) pendingDir = FileSystem::Get().ParentOf(current);
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_ARROW_ROTATE_RIGHT)) Reload();
    ImGui::SameLine();

    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputText("##path", pathBuf, sizeof(pathBuf), ImGuiInputTextFlags_EnterReturnsTrue)) pendingDir = FileSystem::FromUtf8(pathBuf);

    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::InputTextWithHint("##filter", "Filter by name...", filterBuf, sizeof(filterBuf))) Filter();
    ImGui::SameLine();
    if (ImGui::Checkbox("Hidden", &filter.showHidden)) Filter();

    if (!error.empty()) ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", error.c_str());

    const float footerHeight = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
    const ImGuiTableFlags tableFlags =
        ImGuiTableFlags_Sortable | ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg |
        ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersV | ImGuiTableFlags_SizingStretchProp;

    if (ImGui::BeginTable("##files", 3, tableFlags, ImVec2(0.0f, -footerHeight)))
    {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthStretch,
            3.0f, static_cast<ImGuiID>(SortColumn::Name));
        ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch,
            1.0f, static_cast<ImGuiID>(SortColumn::Size));
        ImGui::TableSetupColumn("Modified", ImGuiTableColumnFlags_WidthStretch,
            1.5f, static_cast<ImGuiID>(SortColumn::Modified));
        ImGui::TableHeadersRow();

        if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs())
        {
            if (specs->SpecsDirty && specs->SpecsCount > 0)
            {
                sortColumn = static_cast<SortColumn>(specs->Specs[0].ColumnUserID);
                sortAscending = specs->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
                Sort();
                specs->SpecsDirty = false;
            }
        }

        ImGuiListClipper clipper;
        clipper.Begin(visible.size());
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                const FileEntry& e = entries[visible[row]];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();

                ImGui::PushID(row);
                const std::string label = (e.isDir ? "[DIR]  " : "       ") + e.name;
                const bool isSelected = (e.path == selected);

                if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
                {
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    {
                        if (e.isDir) pendingDir = e.path;
                        else
                        {
                            selected = e.path;
                            chosen = true;
                        }
                    }
                    else if (!e.isDir) selected = e.path;
                }
                ImGui::PopID();

                ImGui::TableNextColumn();
                if (!e.isDir) ImGui::TextUnformatted(FileSystem::FormatSize(e.size).c_str());

                ImGui::TableNextColumn();
                ImGui::TextUnformatted(FileSystem::FormatTime(e.modified).c_str());
            }
        }
        ImGui::EndTable();
    }

    const std::string selName = selected.empty() ? std::string("(none)") : FileSystem::ToUtf8(selected.filename());
    ImGui::Text("Selected: %s", selName.c_str());
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 60.0f + ImGui::GetCursorPosX());
    ImGui::BeginDisabled(selected.empty());
    if (ImGui::Button("Open", ImVec2(60.0f, 0.0f))) chosen = true;
    ImGui::EndDisabled();

    ImGui::End();

    if (!pendingDir.empty()) Navigate(pendingDir);

    if (chosen) /* file opened */;
}

bool FileManagerWindow::IsInsideWindow(Vector2 pos)
{
    return pos.x >= position.x &&
        pos.x <= position.x + size.x &&
        pos.y >= position.y &&
        pos.y <= position.y + size.y;
}

bool FileManagerWindow::Navigate(const fs::path& dir)
{
    std::error_code ec;
    fs::path resolved = FileSystem::Get().Resolve(dir, ec);
    if (ec)
    {
        error = "Cannot open \"" + FileSystem::ToUtf8(dir) + "\": " + ec.message();
        return false;
    }

    current = std::move(resolved);
    selected.clear();
    std::snprintf(pathBuf, sizeof(pathBuf), "%s", FileSystem::ToUtf8(current).c_str());
    Reload();
    return true;
}

void FileManagerWindow::SetExtensions(std::vector<std::string> extensions)
{
    for (auto& e : extensions) e = FileSystem::ToLower(e);
    filter.extensions = std::move(extensions);
    Filter();
}

void FileManagerWindow::Reload()
{
    error.clear();
    std::error_code ec;
    entries = FileSystem::Get().ListDirectory(current, ec);
    if (ec) error = "Cannot read directory: " + ec.message();
    Sort();
}

void FileManagerWindow::Sort()
{
    FileSystem::Get().Sort(entries, sortColumn, sortAscending);
    Filter();
}

void FileManagerWindow::Filter()
{
    filter.text = filterBuf;
    visible = FileSystem::Get().Filter(entries, filter);
}

// Auto-registration of the ConfigurationWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<FileManagerWindow>(); });
}